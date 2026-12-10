namespace RfidAccess.Server.Domain;

public class Command
{
    public long Id { get; set; }
    public int DeviceId { get; set; }
    public Device? Device { get; set; }
    public string Type { get; set; } = string.Empty;
    public int DurationMs { get; set; }
    public DateTimeOffset CreatedAtUtc { get; set; }
    public DateTimeOffset? ExpiresAtUtc { get; set; }
    public DateTimeOffset? IssuedAtUtc { get; set; }
}