namespace RfidAccess.Server.Contracts;

public sealed record DeviceEventBatchRequest(
    string? BootId,
    long? SentUptimeMs,
    IReadOnlyList<DeviceEventRequest>? Events);