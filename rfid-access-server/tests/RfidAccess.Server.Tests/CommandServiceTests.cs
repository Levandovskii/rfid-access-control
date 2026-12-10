using Microsoft.EntityFrameworkCore;
using Microsoft.Extensions.Logging.Abstractions;

using RfidAccess.Server.Domain;
using RfidAccess.Server.Services;

namespace RfidAccess.Server.Tests;

[Collection("database")]
public class CommandServiceTests(DatabaseFixture fixture)
{
    [Fact]
    public async Task EnqueueDeduplicatesAndDequeueIssuesOnce()
    {
        await using var db = fixture.CreateContext();
        var device = await db.Devices.SingleAsync(entry => entry.PublicId == "door-1");
        var service = new CommandService(db, NullLogger<CommandService>.Instance);

        var first = await service.EnqueueOpenAsync(device, 3000, CancellationToken.None);
        var second = await service.EnqueueOpenAsync(device, 3000, CancellationToken.None);

        Assert.Equal(first.Id, second.Id);
        Assert.True(first.ExpiresAtUtc > DateTimeOffset.UtcNow);

        var issued = await service.DequeueAsync(device, CancellationToken.None);

        Assert.NotNull(issued);
        Assert.Equal(first.Id, issued!.Id);
        Assert.NotNull(issued.IssuedAtUtc);
        Assert.Null(await service.DequeueAsync(device, CancellationToken.None));
    }

    [Fact]
    public async Task ExpiredCommandIsNotIssuedAndIsReplaced()
    {
        await using var db = fixture.CreateContext();
        var device = await db.Devices.SingleAsync(entry => entry.PublicId == "door-1");
        var now = DateTimeOffset.UtcNow;
        db.Commands.Add(new Command
        {
            DeviceId = device.Id,
            Type = "open",
            DurationMs = 3000,
            CreatedAtUtc = now.AddMinutes(-5),
            ExpiresAtUtc = now.AddMinutes(-4),
        });
        await db.SaveChangesAsync();
        var service = new CommandService(db, NullLogger<CommandService>.Instance);

        Assert.Null(await service.DequeueAsync(device, CancellationToken.None));

        var replacement = await service.EnqueueOpenAsync(device, 3000, CancellationToken.None);

        Assert.True(replacement.ExpiresAtUtc > DateTimeOffset.UtcNow);
        Assert.True(await db.Commands.AnyAsync(entry => entry.Id == replacement.Id && entry.IssuedAtUtc == null));
    }
}
