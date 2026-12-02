using Microsoft.EntityFrameworkCore;

using RfidAccess.Server.Data;
using RfidAccess.Server.Domain;

namespace RfidAccess.Server.Services;

public class CommandService(AppDbContext db)
{
    public async Task<Command?> DequeueAsync(Device device, CancellationToken cancellationToken)
    {
        var command = await db.Commands
            .Where(entry => entry.DeviceId == device.Id && entry.IssuedAtUtc == null)
            .OrderBy(entry => entry.Id)
            .FirstOrDefaultAsync(cancellationToken);
        if (command is null)
        {
            return null;
        }

        command.IssuedAtUtc = DateTimeOffset.UtcNow;
        await db.SaveChangesAsync(cancellationToken);
        return command;
    }

    public async Task<Command> EnqueueOpenAsync(
        Device device,
        int durationMs,
        CancellationToken cancellationToken)
    {
        var pending = await db.Commands.FirstOrDefaultAsync(
            entry => entry.DeviceId == device.Id
                && entry.Type == "open"
                && entry.IssuedAtUtc == null,
            cancellationToken);
        if (pending is not null)
        {
            return pending;
        }

        var command = new Command
        {
            DeviceId = device.Id,
            Type = "open",
            DurationMs = durationMs,
            CreatedAtUtc = DateTimeOffset.UtcNow,
        };
        db.Commands.Add(command);
        try
        {
            await db.SaveChangesAsync(cancellationToken);
            return command;
        }
        catch (DbUpdateException)
        {
            db.Entry(command).State = EntityState.Detached;
            var existing = await db.Commands.FirstOrDefaultAsync(
                entry => entry.DeviceId == device.Id
                    && entry.Type == "open"
                    && entry.IssuedAtUtc == null,
                cancellationToken);
            if (existing is not null)
            {
                return existing;
            }
            throw;
        }
    }
}