using Microsoft.EntityFrameworkCore;

using RfidAccess.Server.Data;
using RfidAccess.Server.Domain;

namespace RfidAccess.Server.Services;

public class CommandService(AppDbContext db, ILogger<CommandService> logger)
{
    public async Task<Command?> DequeueAsync(Device device, CancellationToken cancellationToken)
    {
        await using var transaction = await db.Database.BeginTransactionAsync(cancellationToken);
        var command = await db.Commands
            .FromSql($"""
                SELECT * FROM "commands"
                WHERE "device_id" = {device.Id}
                  AND "issued_at_utc" IS NULL
                  AND "expires_at_utc" > now()
                ORDER BY "id"
                FOR UPDATE SKIP LOCKED
                LIMIT 1
                """)
            .OrderBy(command => command.Id)
            .FirstOrDefaultAsync(cancellationToken);
        if (command is null)
        {
            await transaction.CommitAsync(cancellationToken);
            return null;
        }

        command.IssuedAtUtc = DateTimeOffset.UtcNow;
        await db.SaveChangesAsync(cancellationToken);
        await transaction.CommitAsync(cancellationToken);
        return command;
    }

    public async Task<Command> EnqueueOpenAsync(
        Device device,
        int durationMs,
        CancellationToken cancellationToken)
    {
        var now = DateTimeOffset.UtcNow;
        var pending = await db.Commands
            .OrderBy(entry => entry.Id)
            .FirstOrDefaultAsync(
                entry => entry.DeviceId == device.Id
                    && entry.Type == "open"
                    && entry.IssuedAtUtc == null,
                cancellationToken);
        if (pending is not null && pending.ExpiresAtUtc is not null && pending.ExpiresAtUtc > now)
        {
            logger.LogInformation(
                "open command device={DeviceId} command={CommandId} durationMs={DurationMs} reused=true",
                device.PublicId,
                pending.Id,
                pending.DurationMs);
            return pending;
        }
        if (pending is not null)
        {
            pending.IssuedAtUtc = now;
            await db.SaveChangesAsync(cancellationToken);
            logger.LogInformation(
                "open command device={DeviceId} command={CommandId} expired=true",
                device.PublicId,
                pending.Id);
        }

        var command = new Command
        {
            DeviceId = device.Id,
            Type = "open",
            DurationMs = durationMs,
            CreatedAtUtc = now,
            ExpiresAtUtc = now.AddSeconds(30),
        };
        db.Commands.Add(command);
        try
        {
            await db.SaveChangesAsync(cancellationToken);
            logger.LogInformation(
                "open command device={DeviceId} command={CommandId} durationMs={DurationMs} reused=false",
                device.PublicId,
                command.Id,
                command.DurationMs);
            return command;
        }
        catch (DbUpdateException)
        {
            db.Entry(command).State = EntityState.Detached;
            var existing = await db.Commands
                .OrderBy(entry => entry.Id)
                .FirstOrDefaultAsync(
                    entry => entry.DeviceId == device.Id
                        && entry.Type == "open"
                        && entry.IssuedAtUtc == null,
                    cancellationToken);
            if (existing is not null)
            {
                logger.LogInformation(
                    "open command device={DeviceId} command={CommandId} durationMs={DurationMs} reused=true",
                    device.PublicId,
                    existing.Id,
                    existing.DurationMs);
                return existing;
            }
            throw;
        }
    }
}