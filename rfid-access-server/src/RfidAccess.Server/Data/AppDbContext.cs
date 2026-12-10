using Microsoft.EntityFrameworkCore;

using RfidAccess.Server.Domain;

namespace RfidAccess.Server.Data;

public class AppDbContext(DbContextOptions<AppDbContext> options) : DbContext(options)
{
    private static readonly byte[] _deviceKeyHash = Convert.FromHexString(
        "80E9CC9950262D3718E89F4574F2F2A8"
        + "742DEA2AF97E371E6145B9E85F90B2D8");

    public DbSet<User> Users => Set<User>();
    public DbSet<Card> Cards => Set<Card>();
    public DbSet<Device> Devices => Set<Device>();
    public DbSet<AccessEvent> AccessEvents => Set<AccessEvent>();
    public DbSet<Command> Commands => Set<Command>();

    protected override void OnModelCreating(ModelBuilder modelBuilder)
    {
        modelBuilder.Entity<User>(entity =>
        {
            entity.Property(user => user.Name).HasMaxLength(100).IsRequired();
        });

        modelBuilder.Entity<Card>(entity =>
        {
            entity.Property(card => card.Uid).HasMaxLength(16).IsRequired();
            entity.HasIndex(card => card.Uid).IsUnique();
            entity.HasOne(card => card.User)
                .WithMany(user => user.Cards)
                .HasForeignKey(card => card.UserId)
                .OnDelete(DeleteBehavior.Restrict);
            entity.HasIndex(card => card.DeviceId);
            entity.HasOne(card => card.Device)
                .WithMany(device => device.Cards)
                .HasForeignKey(card => card.DeviceId)
                .OnDelete(DeleteBehavior.Restrict);
        });

        modelBuilder.Entity<Device>(entity =>
        {
            entity.Property(device => device.PublicId).HasMaxLength(50).IsRequired();
            entity.Property(device => device.Name).HasMaxLength(100).IsRequired();
            entity.Property(device => device.ApiKeyHash).IsRequired();
            entity.HasIndex(device => device.PublicId).IsUnique();
            entity.HasIndex(device => device.ApiKeyHash).IsUnique();
        });

        modelBuilder.Entity<AccessEvent>(entity =>
        {
            entity.Property(accessEvent => accessEvent.Uid).HasMaxLength(16).IsRequired();
            entity.Property(accessEvent => accessEvent.Reason).HasMaxLength(64).IsRequired();
            entity.Property(accessEvent => accessEvent.Source).HasMaxLength(16).IsRequired();
            entity.Property(accessEvent => accessEvent.DeviceBootId).HasMaxLength(16);
            entity.HasIndex(accessEvent => new { accessEvent.DeviceId, accessEvent.CreatedAtUtc });
            entity.HasIndex(accessEvent => accessEvent.CreatedAtUtc);
            entity.HasIndex(accessEvent => new
            {
                accessEvent.DeviceId,
                accessEvent.DeviceBootId,
                accessEvent.DeviceEventId,
            })
                .IsUnique()
                .HasFilter("\"device_event_id\" IS NOT NULL");
            entity.HasOne(accessEvent => accessEvent.Device)
                .WithMany()
                .HasForeignKey(accessEvent => accessEvent.DeviceId)
                .OnDelete(DeleteBehavior.Restrict);
            entity.HasOne(accessEvent => accessEvent.Card)
                .WithMany()
                .HasForeignKey(accessEvent => accessEvent.CardId)
                .OnDelete(DeleteBehavior.SetNull);
            entity.HasOne(accessEvent => accessEvent.User)
                .WithMany()
                .HasForeignKey(accessEvent => accessEvent.UserId)
                .OnDelete(DeleteBehavior.SetNull);
        });

        modelBuilder.Entity<Command>(entity =>
        {
            entity.Property(command => command.Type).HasMaxLength(16).IsRequired();
            entity.HasIndex(command => new { command.DeviceId, command.IssuedAtUtc });
            entity.HasIndex(command => command.IssuedAtUtc);
            entity.HasIndex(command => new { command.DeviceId, command.Type })
                .IsUnique()
                .HasFilter("\"issued_at_utc\" IS NULL AND \"type\" = 'open'");
            entity.HasOne(command => command.Device)
                .WithMany(device => device.Commands)
                .HasForeignKey(command => command.DeviceId)
                .OnDelete(DeleteBehavior.Cascade);
        });

        Seed(modelBuilder);
    }

    private static void Seed(ModelBuilder modelBuilder)
    {
        modelBuilder.Entity<User>().HasData(
            new User { Id = 1, Name = "Иван Петров", IsActive = true },
            new User { Id = 2, Name = "Заблокированный", IsActive = false });

        modelBuilder.Entity<Card>().HasData(
            new Card { Id = 1, Uid = "1467808E", UserId = 1, DeviceId = 1, IsActive = true },
            new Card { Id = 2, Uid = "AB672D54", UserId = 1, DeviceId = 1, IsActive = true },
            new Card { Id = 3, Uid = "04DEADBE", UserId = 2, DeviceId = 1, IsActive = false });

        modelBuilder.Entity<Device>().HasData(
            new Device
            {
                Id = 1,
                PublicId = "door-1",
                Name = "Учебный стенд",
                ApiKeyHash = _deviceKeyHash,
                IsActive = true,
            });
    }
}