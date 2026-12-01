namespace RfidAccess.Server.Contracts;

public sealed record DeviceEventRequest(
    long EventId,
    string? Uid,
    string? Decision,
    string? Reason,
    long? UptimeMs);