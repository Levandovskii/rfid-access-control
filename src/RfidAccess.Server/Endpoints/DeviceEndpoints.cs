using Microsoft.EntityFrameworkCore;

using RfidAccess.Server.Auth;
using RfidAccess.Server.Contracts;
using RfidAccess.Server.Data;
using RfidAccess.Server.Services;

namespace RfidAccess.Server.Endpoints;

public static class DeviceEndpoints
{
    public static IEndpointRouteBuilder MapDeviceEndpoints(this IEndpointRouteBuilder app)
    {
        var group = app.MapGroup("/api").WithTags("Device");

        group.MapPost("/access/check", CheckAccessAsync)
            .WithName("CheckAccess")
            .Produces<AccessCheckResponse>(StatusCodes.Status200OK)
            .Produces(StatusCodes.Status400BadRequest)
            .Produces(StatusCodes.Status401Unauthorized);

        group.MapGet("/device/commands", GetCommandAsync)
            .WithName("GetCommand")
            .Produces<CommandResponse>(StatusCodes.Status200OK)
            .Produces(StatusCodes.Status204NoContent)
            .Produces(StatusCodes.Status400BadRequest)
            .Produces(StatusCodes.Status401Unauthorized);

        group.MapGet("/device/access-list", GetAccessListAsync)
            .WithName("GetAccessList")
            .Produces<AccessListResponse>(StatusCodes.Status200OK)
            .Produces(StatusCodes.Status204NoContent)
            .Produces(StatusCodes.Status401Unauthorized)
            .Produces(StatusCodes.Status409Conflict);

        group.MapPost("/device/events", PostEventsAsync)
            .WithName("PostDeviceEvents")
            .Produces<DeviceEventBatchResponse>(StatusCodes.Status200OK)
            .Produces(StatusCodes.Status400BadRequest)
            .Produces(StatusCodes.Status401Unauthorized)
            .Produces(StatusCodes.Status409Conflict);

        return app;
    }

    private static async Task<IResult> CheckAccessAsync(
        AccessCheckRequest request,
        HttpContext http,
        AppDbContext db,
        AccessService accessService,
        CancellationToken cancellationToken)
    {
        var device = await DeviceAuthenticator.AuthenticateAsync(http.Request, db, cancellationToken);
        if (device is null)
        {
            return Results.Unauthorized();
        }

        if (!string.Equals(request.DeviceId, device.PublicId, StringComparison.Ordinal))
        {
            return Results.BadRequest(new { error = "deviceId does not match the API key" });
        }

        var uid = UidNormalizer.Normalize(request.Uid);
        if (uid is null)
        {
            return Results.BadRequest(new { error = "uid must contain 8 or 14 hexadecimal characters" });
        }

        var decision = await accessService.CheckAsync(device, uid, cancellationToken);
        return Results.Ok(new AccessCheckResponse(decision.Allowed, decision.Name));
    }

    private static async Task<IResult> GetCommandAsync(
        string? deviceId,
        HttpContext http,
        AppDbContext db,
        CommandService commandService,
        CancellationToken cancellationToken)
    {
        var device = await DeviceAuthenticator.AuthenticateAsync(http.Request, db, cancellationToken);
        if (device is null)
        {
            return Results.Unauthorized();
        }

        if (!string.Equals(deviceId, device.PublicId, StringComparison.Ordinal))
        {
            return Results.BadRequest(new { error = "deviceId does not match the API key" });
        }

        var command = await commandService.DequeueAsync(device, cancellationToken);
        return command is null
            ? Results.NoContent()
            : Results.Ok(new CommandResponse(command.Id, command.Type, command.DurationMs));
    }

    private static async Task<IResult> GetAccessListAsync(
        string? currentVersion,
        HttpContext http,
        AppDbContext db,
        AccessListService accessListService,
        CancellationToken cancellationToken)
    {
        var device = await DeviceAuthenticator.AuthenticateAsync(http.Request, db, cancellationToken);
        if (device is null)
        {
            return Results.Unauthorized();
        }

        var result = await accessListService.GetAsync(device, currentVersion, cancellationToken);
        if (result.TooMany)
        {
            return Results.Problem(
                $"access list exceeds {AccessListService.MaxCards} cards",
                statusCode: StatusCodes.Status409Conflict);
        }

        return result.NotModified
            ? Results.NoContent()
            : Results.Ok(result.Response);
    }

    private static async Task<IResult> PostEventsAsync(
        DeviceEventBatchRequest request,
        HttpContext http,
        AppDbContext db,
        DeviceEventService deviceEventService,
        CancellationToken cancellationToken)
    {
        var device = await DeviceAuthenticator.AuthenticateAsync(http.Request, db, cancellationToken);
        if (device is null)
        {
            return Results.Unauthorized();
        }

        var outcome = await deviceEventService.ProcessAsync(device, request, cancellationToken);
        return outcome.Error is null
            ? Results.Ok(outcome.Response)
            : Results.Json(new { error = outcome.Error }, statusCode: outcome.StatusCode);
    }
}