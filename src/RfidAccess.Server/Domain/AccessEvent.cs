namespace RfidAccess.Server.Domain;

public class AccessEvent
{
    public long Id { get; set; }
    public int DeviceId { get; set; }
    public Device? Device { get; set; }
    public string Uid { get; set; } = string.Empty;
    public int? CardId { get; set; }
    public Card? Card { get; set; }
    public int? UserId { get; set; }
    public User? User { get; set; }
    public bool Allowed { get; set; }
    public string Reason { get; set; } = string.Empty;
    public string Source { get; set; } = string.Empty;
    public string? DeviceBootId { get; set; }
    public long? DeviceEventId { get; set; }
    public long? DeviceUptimeMs { get; set; }
    public DateTimeOffset CreatedAtUtc { get; set; }
}