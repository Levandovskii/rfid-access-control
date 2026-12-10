using Microsoft.EntityFrameworkCore;
using Microsoft.Extensions.Configuration;
using Microsoft.Extensions.DependencyInjection;
using Microsoft.Extensions.Logging.Abstractions;

using RfidAccess.Server.Auth;
using RfidAccess.Server.Data;
using RfidAccess.Server.Domain;
using RfidAccess.Server.Services;

namespace RfidAccess.Server.Tests;

[Collection("database")]
public class RetentionServiceTests(DatabaseFixture fixture)
{
    [Fact]
    public async Task OldEventsAndIssuedCommandsAreRemoved()
    {
        var now = DateTimeOffset.UtcNow;
        await using (var db = fixture.CreateContext())
        {
            var device = new Device
            {
                PublicId = "door-retention",
                Name = "retention",
                ApiKeyHash = ApiKeyHasher.Hash("retention-key"),
                IsActive = true,
            };
            db.Devices.Add(device);
            await db.SaveChangesAsync();
            db.AccessEvents.AddRange(
                new AccessEvent
                {
                    DeviceId = device.Id,
                    Uid = "DEADBEEF",
                    Allowed = true,
                    Reason = "allowed",
                    Source = "Online",
                    CreatedAtUtc = now.AddHours(-2),
                },
                new AccessEvent
                {
                    DeviceId = device.Id,
                    Uid = "DEADBEEF",
                    Allowed = true,
                    Reason = "allowed",
                    Source = "Online",
                    CreatedAtUtc = now,
                });
            db.Commands.AddRange(
                new Command
                {
                    DeviceId = device.Id,
                    Type = "open",
                    DurationMs = 3000,
                    CreatedAtUtc = now.AddHours(-2),
                    IssuedAtUtc = now.AddHours(-2),
                },
                new Command
                {
                    DeviceId = device.Id,
                    Type = "open",
                    DurationMs = 3000,
                    CreatedAtUtc = now,
                });
            await db.SaveChangesAsync();
        }

        var configuration = new ConfigurationBuilder()
            .AddInMemoryCollection(new Dictionary<string, string?> { ["Retention:Hours"] = "1" })
            .Build();
        var services = new ServiceCollection();
        services.AddDbContext<AppDbContext>(options => options
            .UseNpgsql(fixture.ConnectionString)
            .UseSnakeCaseNamingConvention());
        await using var provider = services.BuildServiceProvider();
        var service = new AccessEventRetentionService(
            provider.GetRequiredService<IServiceScopeFactory>(),
            configuration,
            NullLogger<AccessEventRetentionService>.Instance);

        await service.StartAsync(CancellationToken.None);
        await Task.Delay(TimeSpan.FromSeconds(1));
        await service.StopAsync(CancellationToken.None);

        await using var check = fixture.CreateContext();
        Assert.False(await check.AccessEvents.AnyAsync(entry => entry.CreatedAtUtc < now.AddHours(-1)));
        Assert.True(await check.AccessEvents.AnyAsync(entry => entry.Uid == "DEADBEEF" && entry.CreatedAtUtc >= now));
        Assert.False(await check.Commands.AnyAsync(entry => entry.IssuedAtUtc != null && entry.IssuedAtUtc < now.AddHours(-1)));
    }
}
