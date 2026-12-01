using Microsoft.EntityFrameworkCore;

using RfidAccess.Server.Data;
using RfidAccess.Server.Domain;

namespace RfidAccess.Server.Services;

public sealed record AccessDecision(bool Allowed, string Name, string Reason);

public class AccessService(AppDbContext db, ILogger<AccessService> logger)
{
    public async Task<AccessDecision> CheckAsync(
        Device device,
        string uid,
        CancellationToken cancellationToken)
    {
        var card = await db.Cards
            .Include(entry => entry.User)
            .AsNoTracking()
            .FirstOrDefaultAsync(entry => entry.Uid == uid, cancellationToken);

        var allowed = card is { IsActive: true, User.IsActive: true, DeviceId: var deviceId }
            && deviceId == device.Id;
        var reason = card switch
        {
            null => "unknown-card",
            { DeviceId: var cardDeviceId } when cardDeviceId != device.Id => "wrong-device",
            { IsActive: false } => "inactive-card",
            { User.IsActive: false } => "inactive-user",
            _ => "allowed",
        };

        db.AccessEvents.Add(new AccessEvent
        {
            DeviceId = device.Id,
            Uid = uid,
            CardId = card?.Id,
            UserId = card?.UserId,
            Allowed = allowed,
            Reason = reason,
            Source = "Online",
            CreatedAtUtc = DateTimeOffset.UtcNow,
        });
        await db.SaveChangesAsync(cancellationToken);

        logger.LogInformation(
            "Access check device={DeviceId} uid={Uid} allowed={Allowed} reason={Reason}",
            device.PublicId,
            uid,
            allowed,
            reason);

        return new AccessDecision(allowed, allowed ? card!.User!.Name : string.Empty, reason);
    }
}