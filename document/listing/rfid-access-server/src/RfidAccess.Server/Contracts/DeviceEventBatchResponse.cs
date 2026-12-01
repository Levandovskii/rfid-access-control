namespace RfidAccess.Server.Contracts;

public sealed record DeviceEventBatchResponse(int Accepted, int Duplicates);