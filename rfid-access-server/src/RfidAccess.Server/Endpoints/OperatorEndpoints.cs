using Microsoft.EntityFrameworkCore;

using RfidAccess.Server.Auth;
using RfidAccess.Server.Contracts;
using RfidAccess.Server.Data;
using RfidAccess.Server.Services;

namespace RfidAccess.Server.Endpoints;

public static class OperatorEndpoints
{
    private const int DefaultDurationMs = 3000;
    private const int MinimumDurationMs = 100;
    private const int MaximumDurationMs = 10000;

    public static IEndpointRouteBuilder MapOperatorEndpoints(this IEndpointRouteBuilder app)
    {
        var group = app.MapGroup("/api").WithTags("Operator");

        group.MapPost("/devices/{deviceId}/open", OpenAsync)
            .WithName("OpenDevice")
            .Produces<CommandResponse>(StatusCodes.Status200OK)
            .Produces(StatusCodes.Status400BadRequest)
            .Produces(StatusCodes.Status401Unauthorized)
            .Produces(StatusCodes.Status404NotFound)
            .Produces(StatusCodes.Status503ServiceUnavailable);

        return app;
    }

    private static async Task<IResult> OpenAsync(
        string deviceId,
        OpenRequest request,
        HttpContext http,
        IConfiguration configuration,
        AppDbContext db,
        CommandService commandService,
        CancellationToken cancellationToken)
    {
        if (!AdminAuthenticator.IsConfigured(configuration))
        {
            return Results.Problem(
                "Admin API key is not configured.",
                statusCode: StatusCodes.Status503ServiceUnavailable);
        }

        if (!AdminAuthenticator.IsAuthorized(http.Request, configuration))
        {
            return Results.Unauthorized();
        }

        var durationMs = request.DurationMs ?? DefaultDurationMs;
        if (durationMs is < MinimumDurationMs or > MaximumDurationMs)
        {
            return Results.BadRequest(new
            {
                error = $"durationMs must be between {MinimumDurationMs} and {MaximumDurationMs}",
            });
        }

        var device = await db.Devices
            .AsNoTracking()
            .OrderBy(entry => entry.Id)
            .FirstOrDefaultAsync(
                entry => entry.PublicId == deviceId && entry.IsActive,
                cancellationToken);
        if (device is null)
        {
            return Results.NotFound();
        }

        var command = await commandService.EnqueueOpenAsync(device, durationMs, cancellationToken);
        return Results.Ok(new CommandResponse(command.Id, command.Type, command.DurationMs));
    }
}