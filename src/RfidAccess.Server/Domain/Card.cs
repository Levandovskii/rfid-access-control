namespace RfidAccess.Server.Domain;

public class Card
{
    public int Id { get; set; }
    public string Uid { get; set; } = string.Empty;
    public int UserId { get; set; }
    public User? User { get; set; }
    public int DeviceId { get; set; }
    public Device? Device { get; set; }
    public bool IsActive { get; set; } = true;
}