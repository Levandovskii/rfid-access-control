using Microsoft.AspNetCore.Http;
using Microsoft.EntityFrameworkCore;
using Microsoft.Extensions.Logging.Abstractions;

using RfidAccess.Server.Contracts;
using RfidAccess.Server.Services;

namespace RfidAccess.Server.Tests;

[Collection("database")]
public class DeviceEventServiceTests(DatabaseFixture fixture)
{
    [Fact]
    public async Task BatchIsIdempotentAndConflictingEventIsRejected()
    {
        await using var db = fixture.CreateContext();
        var device = await db.Devices.SingleAsync(entry => entry.PublicId == "door-1");
        var service = new DeviceEventService(db, NullLogger<DeviceEventService>.Instance);
        var batch = new DeviceEventBatchRequest(
            "0123456789abcdef",
            new[]
            {
                new DeviceEventRequest(101, "1467808E", "allowed", "local_allowed", 1000),
                new DeviceEventRequest(102, "A9BDC1B9", "denied", "unknown_uid", 2000),
            });

        var first = await service.ProcessAsync(device, batch, CancellationToken.None);
        Assert.Equal(2, first.Response!.Accepted);
        Assert.Equal(0, first.Response.Duplicates);

        var repeat = await service.ProcessAsync(device, batch, CancellationToken.None);
        Assert.Equal(0, repeat.Response!.Accepted);
        Assert.Equal(2, repeat.Response.Duplicates);

        var conflict = new DeviceEventBatchRequest(
            "0123456789abcdef",
            new[] { new DeviceEventRequest(101, "1467808E", "denied", "unknown_uid", 3000) });
        var rejected = await service.ProcessAsync(device, conflict, CancellationToken.None);

        Assert.Equal(StatusCodes.Status409Conflict, rejected.StatusCode);
        Assert.NotNull(rejected.Error);
    }
}
