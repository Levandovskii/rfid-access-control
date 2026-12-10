using Microsoft.EntityFrameworkCore;

using RfidAccess.Server.Auth;
using RfidAccess.Server.Domain;
using RfidAccess.Server.Services;

namespace RfidAccess.Server.Tests;

[Collection("database")]
public class AccessListServiceTests(DatabaseFixture fixture)
{
    [Fact]
    public async Task TooManyCardsAreRejected()
    {
        await using var db = fixture.CreateContext();
        var device = new Device
        {
            PublicId = "door-many",
            Name = "many",
            ApiKeyHash = ApiKeyHasher.Hash("many-key"),
            IsActive = true,
        };
        db.Devices.Add(device);
        await db.SaveChangesAsync();
        var cards = Enumerable.Range(0, AccessListService.MaxCards + 1)
            .Select(index => new Card
            {
                Uid = index.ToString("X8"),
                UserId = 1,
                DeviceId = device.Id,
                IsActive = true,
            })
            .ToArray();
        db.Cards.AddRange(cards);
        await db.SaveChangesAsync();
        var service = new AccessListService(db);

        var result = await service.GetAsync(device, null, CancellationToken.None);

        Assert.True(result.TooMany);
        Assert.Null(result.Response);
    }

    [Fact]
    public async Task VersionIsStableAndSupportsNotModified()
    {
        await using var db = fixture.CreateContext();
        var device = await db.Devices.SingleAsync(entry => entry.PublicId == "door-1");
        var service = new AccessListService(db);

        var first = await service.GetAsync(device, null, CancellationToken.None);
        var second = await service.GetAsync(device, first.Response!.Version, CancellationToken.None);

        Assert.False(first.NotModified);
        Assert.True(second.NotModified);
        Assert.Null(second.Response);
    }
}
