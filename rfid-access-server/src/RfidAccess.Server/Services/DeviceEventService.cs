using Microsoft.EntityFrameworkCore;

using RfidAccess.Server.Contracts;
using RfidAccess.Server.Data;
using RfidAccess.Server.Domain;

namespace RfidAccess.Server.Services;

public sealed record DeviceEventBatchOutcome(
    DeviceEventBatchResponse? Response,
    string? Error,
    int StatusCode);

public class DeviceEventService(AppDbContext db, ILogger<DeviceEventService> logger)
{
    private const int MaxEvents = 10;

    private static readonly HashSet<string> _decisions = ["allowed", "denied", "error"];
    private static readonly HashSet<string> _reasons = ["local_allowed", "unknown_uid", "cache_unavailable"];

    public async Task<DeviceEventBatchOutcome> ProcessAsync(
        Device device,
        DeviceEventBatchRequest request,
        CancellationToken cancellationToken)
    {
        if (request.Events is null || request.Events.Count is < 1 or > MaxEvents)
        {
            return Error($"events must contain from 1 to {MaxEvents} items", StatusCodes.Status400BadRequest);
        }

        if (!IsHex(request.BootId, 16))
        {
            return Error("bootId must contain 16 hexadecimal characters", StatusCodes.Status400BadRequest);
        }

        var seenEventIds = new HashSet<long>();
        var normalized = new List<(DeviceEventRequest Event, string Uid, bool Allowed)>();
        foreach (var entry in request.Events)
        {
            if (entry.EventId <= 0 || !seenEventIds.Add(entry.EventId))
            {
                return Error("eventId must be positive and unique within the batch", StatusCodes.Status400BadRequest);
            }

            var uid = UidNormalizer.Normalize(entry.Uid);
            if (uid is null)
            {
                return Error("uid must contain 8 or 14 hexadecimal characters", StatusCodes.Status400BadRequest);
            }

            if (entry.UptimeMs is < 0)
            {
                return Error("uptimeMs must not be negative", StatusCodes.Status400BadRequest);
            }

            var decision = entry.Decision ?? string.Empty;
            var reason = entry.Reason ?? string.Empty;
            if (!_decisions.Contains(decision) || !_reasons.Contains(reason))
            {
                return Error("unknown decision or reason", StatusCodes.Status400BadRequest);
            }

            var allowed = decision == "allowed";
            var consistent = decision switch
            {
                "allowed" => reason == "local_allowed",
                "denied" => reason == "unknown_uid",
                _ => reason == "cache_unavailable",
            };
            if (!consistent)
            {
                return Error("decision and reason do not match", StatusCodes.Status400BadRequest);
            }

            normalized.Add((entry, uid, allowed));
        }

        var bootId = request.BootId!;
        await using var transaction = await db.Database.BeginTransactionAsync(cancellationToken);
        await db.Database.ExecuteSqlRawAsync(
            "SELECT pg_advisory_xact_lock(hashtext({0})::bigint)",
            [$"{device.Id}:{bootId}"],
            cancellationToken);

        var eventIds = normalized.Select(item => item.Event.EventId).ToArray();
        var existing = await db.AccessEvents
            .Where(accessEvent => accessEvent.DeviceId == device.Id
                && accessEvent.DeviceBootId == bootId
                && accessEvent.DeviceEventId != null
                && eventIds.Contains(accessEvent.DeviceEventId.Value))
            .ToDictionaryAsync(accessEvent => accessEvent.DeviceEventId!.Value, cancellationToken);

        var duplicates = 0;
        foreach (var (entry, uid, allowed) in normalized)
        {
            if (!existing.TryGetValue(entry.EventId, out var accessEvent))
            {
                continue;
            }

            var sameEvent = accessEvent.Uid == uid
                && accessEvent.Allowed == allowed
                && accessEvent.Reason == entry.Reason
                && accessEvent.DeviceUptimeMs == entry.UptimeMs;
            if (!sameEvent)
            {
                return Error("eventId is already used with different data", StatusCodes.Status409Conflict);
            }

            duplicates++;
        }

        var uids = normalized.Select(item => item.Uid).Distinct().ToArray();
        var cards = await db.Cards
            .AsNoTracking()
            .Where(card => card.DeviceId == device.Id && uids.Contains(card.Uid))
            .ToDictionaryAsync(card => card.Uid, cancellationToken);

        var now = DateTimeOffset.UtcNow;
        var accepted = 0;
        foreach (var (entry, uid, allowed) in normalized)
        {
            if (existing.ContainsKey(entry.EventId))
            {
                continue;
            }

            var card = cards.GetValueOrDefault(uid);
            db.AccessEvents.Add(new AccessEvent
            {
                DeviceId = device.Id,
                Uid = uid,
                CardId = card?.Id,
                UserId = card?.UserId,
                Allowed = allowed,
                Reason = entry.Reason!,
                Source = "Offline",
                DeviceBootId = bootId,
                DeviceEventId = entry.EventId,
                DeviceUptimeMs = entry.UptimeMs,
                CreatedAtUtc = now,
            });
            accepted++;
        }

        try
        {
            await db.SaveChangesAsync(cancellationToken);
            await transaction.CommitAsync(cancellationToken);
        }
        catch (DbUpdateException)
        {
            return Error("event batch conflicts with stored data", StatusCodes.Status409Conflict);
        }

        logger.LogInformation(
            "offline events device={DeviceId} accepted={Accepted} duplicates={Duplicates}",
            device.PublicId,
            accepted,
            duplicates);
        return new DeviceEventBatchOutcome(
            new DeviceEventBatchResponse(accepted, duplicates),
            null,
            StatusCodes.Status200OK);
    }

    private static bool IsHex(string? value, int length)
    {
        return value is { Length: var actualLength }
            && actualLength == length
            && value.All(char.IsAsciiHexDigit);
    }

    private static DeviceEventBatchOutcome Error(string message, int statusCode)
    {
        return new DeviceEventBatchOutcome(null, message, statusCode);
    }
}