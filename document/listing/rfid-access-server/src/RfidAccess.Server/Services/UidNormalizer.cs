namespace RfidAccess.Server.Services;

public static class UidNormalizer
{
    public static string? Normalize(string? value)
    {
        if (string.IsNullOrWhiteSpace(value))
        {
            return null;
        }

        var filtered = value
            .Where(character => !char.IsWhiteSpace(character) && character != ':' && character != '-')
            .ToArray();
        var normalized = new string(filtered).ToUpperInvariant();
        if (normalized.Length is not (8 or 14))
        {
            return null;
        }

        return normalized.All(char.IsAsciiHexDigit) ? normalized : null;
    }
}