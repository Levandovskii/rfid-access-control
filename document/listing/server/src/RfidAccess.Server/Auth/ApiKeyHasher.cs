using System.Security.Cryptography;
using System.Text;

namespace RfidAccess.Server.Auth;

public static class ApiKeyHasher
{
    public static byte[] Hash(string value)
    {
        return SHA256.HashData(Encoding.UTF8.GetBytes(value));
    }
}