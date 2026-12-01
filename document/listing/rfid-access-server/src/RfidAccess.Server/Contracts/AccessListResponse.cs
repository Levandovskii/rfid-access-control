namespace RfidAccess.Server.Contracts;

public sealed record AccessListResponse(string Version, IReadOnlyList<string> Hashes);