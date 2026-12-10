using Microsoft.AspNetCore.Http;
using Microsoft.EntityFrameworkCore;
using Microsoft.Extensions.Configuration;

using RfidAccess.Server.Auth;
using RfidAccess.Server.Domain;

namespace RfidAccess.Server.Tests;

public class AdminAuthenticatorTests
{
    private static IConfiguration Configuration(string key) =>
        new ConfigurationBuilder()
            .AddInMemoryCollection(new Dictionary<string, string?> { ["Admin:ApiKey"] = key })
            .Build();

    [Fact]
    public void AcceptsMatchingKey()
    {
        var context = new DefaultHttpContext();
        context.Request.Headers["X-Admin-Key"] = "test-admin";

        Assert.True(AdminAuthenticator.IsAuthorized(context.Request, Configuration("test-admin")));
    }

    [Fact]
    public void RejectsWrongOrEmptyKey()
    {
        var context = new DefaultHttpContext();
        context.Request.Headers["X-Admin-Key"] = "wrong";

        Assert.False(AdminAuthenticator.IsAuthorized(context.Request, Configuration("test-admin")));
        Assert.False(AdminAuthenticator.IsConfigured(Configuration(string.Empty)));
    }
}

[Collection("database")]
public class DeviceAuthenticatorTests(DatabaseFixture fixture)
{
    [Fact]
    public async Task AcceptsMatchingDeviceKeyAndRejectsWrongKey()
    {
        await using var db = fixture.CreateContext();
        const string key = "test-device-key";
        db.Devices.Add(new Device
        {
            PublicId = "test-device",
            Name = "test",
            ApiKeyHash = ApiKeyHasher.Hash(key),
            IsActive = true,
        });
        await db.SaveChangesAsync();
        var context = new DefaultHttpContext();
        context.Request.Headers["X-Api-Key"] = key;

        var device = await DeviceAuthenticator.AuthenticateAsync(context.Request, db, CancellationToken.None);

        Assert.NotNull(device);
        Assert.Equal("test-device", device!.PublicId);

        context.Request.Headers["X-Api-Key"] = "wrong";
        Assert.Null(await DeviceAuthenticator.AuthenticateAsync(context.Request, db, CancellationToken.None));
    }
}
