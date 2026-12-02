namespace RfidAccess.Server.Contracts;

public sealed record CommandResponse(long Id, string Type, int DurationMs);