namespace RfidAccess.Server.Domain;

public class Device
{
    public int Id { get; set; }
    public string PublicId { get; set; } = string.Empty;
    public string Name { get; set; } = string.Empty;
    public byte[] ApiKeyHash { get; set; } = [];
    public bool IsActive { get; set; } = true;
    public ICollection<Card> Cards { get; set; } = [];
    public ICollection<Command> Commands { get; set; } = [];
}