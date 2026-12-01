using System.Security.Cryptography;
using System.Text;

namespace RfidAccess.Server.Services;

public static class AccessListHasher
{
    private const string UidDomain = "rfid-access-v1:";
    private const string ListDomain = "rfid-access-list-v1\n";

    public static string HashUid(string deviceId, string uid)
    {
        var payload = $"{UidDomain}{deviceId}:{uid}";
        return Convert.ToHexStringLower(SHA256.HashData(Encoding.UTF8.GetBytes(payload)));
    }

    public static string ComputeVersion(IReadOnlyList<string> sortedUids)
    {
        var payload = ListDomain + string.Join('\n', sortedUids);
        return Convert.ToHexStringLower(SHA256.HashData(Encoding.UTF8.GetBytes(payload)));
    }
}