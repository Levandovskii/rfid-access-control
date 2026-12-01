using System.Security.Cryptography;
using System.Text;

namespace RfidAccess.Server.Auth;

public static class AdminAuthenticator
{
    public static bool IsConfigured(IConfiguration configuration)
    {
        return !string.IsNullOrWhiteSpace(configuration["Admin:ApiKey"]);
    }

    public static bool IsAuthorized(HttpRequest request, IConfiguration configuration)
    {
        var expected = configuration["Admin:ApiKey"];
        var provided = request.Headers["X-Admin-Key"].ToString();
        if (string.IsNullOrWhiteSpace(expected) || string.IsNullOrWhiteSpace(provided))
        {
            return false;
        }

        var expectedHash = SHA256.HashData(Encoding.UTF8.GetBytes(expected));
        var providedHash = SHA256.HashData(Encoding.UTF8.GetBytes(provided));
        return CryptographicOperations.FixedTimeEquals(expectedHash, providedHash);
    }
}