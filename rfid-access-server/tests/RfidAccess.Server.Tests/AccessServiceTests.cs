using System.Security.Cryptography;
using System.Text;

using Microsoft.EntityFrameworkCore;
using Microsoft.Extensions.Logging.Abstractions;

using RfidAccess.Server.Domain;
using RfidAccess.Server.Services;

namespace RfidAccess.Server.Tests;

[Collection("database")]
public class AccessServiceTests(DatabaseFixture fixture)
{
    [Fact]
    public async Task AllowedCardIsGrantedAndRecorded()
    {
        await using var db = fixture.CreateContext();
        var device = await db.Devices.SingleAsync(entry => entry.PublicId == "door-1");
        var service = new AccessService(db, NullLogger<AccessService>.Instance);

        var decision = await service.CheckAsync(device, "1467808E", CancellationToken.None);

        Assert.True(decision.Allowed);
        Assert.Equal("allowed", decision.Reason);
        Assert.True(await db.AccessEvents.AnyAsync(
            entry => entry.Uid == "1467808E" && entry.Source == "Online" && entry.Allowed));
    }

    [Fact]
    public async Task UnknownInactiveAndForeignCardsAreDenied()
    {
        await using var db = fixture.CreateContext();
        var device = await db.Devices.SingleAsync(entry => entry.PublicId == "door-1");
        var foreign = new Device
        {
            PublicId = "door-foreign",
            Name = "foreign",
            ApiKeyHash = SHA256.HashData(Encoding.UTF8.GetBytes("foreign-key")),
            IsActive = true,
        };
        db.Devices.Add(foreign);
        await db.SaveChangesAsync();
        db.Cards.Add(new Card { Uid = "04A1B2C3", UserId = 1, DeviceId = foreign.Id, IsActive = true });
        await db.SaveChangesAsync();
        var service = new AccessService(db, NullLogger<AccessService>.Instance);

        Assert.Equal("unknown-card", (await service.CheckAsync(device, "A9BDC1B9", CancellationToken.None)).Reason);
        Assert.Equal("inactive-card", (await service.CheckAsync(device, "04DEADBE", CancellationToken.None)).Reason);
        Assert.Equal("wrong-device", (await service.CheckAsync(device, "04A1B2C3", CancellationToken.None)).Reason);
    }
}
