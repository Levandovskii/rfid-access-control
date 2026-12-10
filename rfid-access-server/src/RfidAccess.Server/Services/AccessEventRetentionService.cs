using Microsoft.EntityFrameworkCore;

using RfidAccess.Server.Data;

namespace RfidAccess.Server.Services;

public sealed class AccessEventRetentionService(
    IServiceScopeFactory scopeFactory,
    IConfiguration configuration,
    ILogger<AccessEventRetentionService> logger) : BackgroundService
{
    private const int DefaultRetentionHours = 24;
    private static readonly TimeSpan SweepInterval = TimeSpan.FromHours(1);

    protected override async Task ExecuteAsync(CancellationToken stoppingToken)
    {
        var retentionHours = configuration.GetValue<int?>("Retention:Hours") ?? DefaultRetentionHours;
        if (retentionHours <= 0)
        {
            logger.LogWarning("retention disabled, hours={Hours}", retentionHours);
            return;
        }

        using var timer = new PeriodicTimer(SweepInterval);
        do
        {
            await SweepAsync(retentionHours, stoppingToken);
        } while (await timer.WaitForNextTickAsync(stoppingToken));
    }

    private async Task SweepAsync(int retentionHours, CancellationToken cancellationToken)
    {
        try
        {
            await using var scope = scopeFactory.CreateAsyncScope();
            var db = scope.ServiceProvider.GetRequiredService<AppDbContext>();
            var cutoff = DateTimeOffset.UtcNow.AddHours(-retentionHours);
            var events = await db.AccessEvents
                .Where(accessEvent => accessEvent.CreatedAtUtc < cutoff)
                .ExecuteDeleteAsync(cancellationToken);
            var commands = await db.Commands
                .Where(command => command.IssuedAtUtc != null && command.IssuedAtUtc < cutoff)
                .ExecuteDeleteAsync(cancellationToken);
            logger.LogInformation(
                "retention removed events={Events} commands={Commands} hours={Hours}",
                events,
                commands,
                retentionHours);
        }
        catch (Exception exception) when (!cancellationToken.IsCancellationRequested)
        {
            logger.LogError(exception, "retention sweep failed");
        }
    }
}
