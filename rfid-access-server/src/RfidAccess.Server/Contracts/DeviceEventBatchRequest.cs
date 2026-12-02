namespace RfidAccess.Server.Contracts;

public sealed record DeviceEventBatchRequest(
    string? BootId,
    IReadOnlyList<DeviceEventRequest>? Events);