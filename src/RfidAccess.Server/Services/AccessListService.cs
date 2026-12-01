using Microsoft.EntityFrameworkCore;

using RfidAccess.Server.Contracts;
using RfidAccess.Server.Data;
using RfidAccess.Server.Domain;

namespace RfidAccess.Server.Services;

public sealed record AccessListResult(bool NotModified, bool TooMany, AccessListResponse? Response);

public class AccessListService(AppDbContext db)
{
    public const int MaxCards = 128;

    public async Task<AccessListResult> GetAsync(
        Device device,
        string? currentVersion,
        CancellationToken cancellationToken)
    {
        var uids = await db.Cards
            .AsNoTracking()
            .Where(card => card.DeviceId == device.Id && card.IsActive && card.User!.IsActive)
            .Select(card => card.Uid)
            .ToListAsync(cancellationToken);
        uids.Sort(StringComparer.Ordinal);
        if (uids.Count > MaxCards)
        {
            return new AccessListResult(false, true, null);
        }

        var version = AccessListHasher.ComputeVersion(uids);
        if (string.Equals(version, currentVersion, StringComparison.OrdinalIgnoreCase))
        {
            return new AccessListResult(true, false, null);
        }

        var hashes = uids
            .Select(uid => AccessListHasher.HashUid(device.PublicId, uid))
            .OrderBy(hash => hash, StringComparer.Ordinal)
            .ToArray();
        return new AccessListResult(false, false, new AccessListResponse(version, hashes));
    }
}