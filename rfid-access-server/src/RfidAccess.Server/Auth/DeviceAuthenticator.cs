using Microsoft.EntityFrameworkCore;

using RfidAccess.Server.Data;
using RfidAccess.Server.Domain;

namespace RfidAccess.Server.Auth;

public static class DeviceAuthenticator
{
    public static async Task<Device?> AuthenticateAsync(
        HttpRequest request,
        AppDbContext db,
        CancellationToken cancellationToken)
    {
        var apiKey = request.Headers["X-Api-Key"].ToString();
        if (string.IsNullOrWhiteSpace(apiKey))
        {
            return null;
        }

        var hash = ApiKeyHasher.Hash(apiKey);
        return await db.Devices
            .AsNoTracking()
            .OrderBy(device => device.Id)
            .FirstOrDefaultAsync(
                device => device.IsActive && device.ApiKeyHash.SequenceEqual(hash),
                cancellationToken);
    }
}