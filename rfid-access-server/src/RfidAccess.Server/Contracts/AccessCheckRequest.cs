namespace RfidAccess.Server.Contracts;

public sealed record AccessCheckRequest(string? DeviceId, string? Uid);