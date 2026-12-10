using Microsoft.EntityFrameworkCore;

using RfidAccess.Server.Data;

namespace RfidAccess.Server.Tests;

public sealed class DatabaseFixture : IAsyncLifetime
{
    public string ConnectionString { get; } =
        Environment.GetEnvironmentVariable("RFID_TEST_DB")
        ?? "Host=localhost;Database=rfid_access_test;Username=levandovski";

    public DbContextOptions<AppDbContext> Options { get; }

    public DatabaseFixture()
    {
        Options = new DbContextOptionsBuilder<AppDbContext>()
            .UseNpgsql(ConnectionString)
            .UseSnakeCaseNamingConvention()
            .Options;
    }

    public AppDbContext CreateContext() => new(Options);

    public async Task InitializeAsync()
    {
        await using var db = CreateContext();
        await db.Database.ExecuteSqlRawAsync("DROP SCHEMA IF EXISTS public CASCADE; CREATE SCHEMA public;");
        await db.Database.EnsureCreatedAsync();
    }

    public async Task DisposeAsync()
    {
        await using var db = CreateContext();
        await db.Database.ExecuteSqlRawAsync("DROP SCHEMA IF EXISTS public CASCADE; CREATE SCHEMA public;");
    }
}

[CollectionDefinition("database", DisableParallelization = true)]
public sealed class DatabaseCollection : ICollectionFixture<DatabaseFixture>;
