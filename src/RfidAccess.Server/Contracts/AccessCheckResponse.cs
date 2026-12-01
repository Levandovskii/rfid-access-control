namespace RfidAccess.Server.Contracts;

public sealed record AccessCheckResponse(bool Allowed, string Name);