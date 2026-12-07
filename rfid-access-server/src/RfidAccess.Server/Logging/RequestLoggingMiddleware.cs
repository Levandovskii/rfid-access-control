using System.Diagnostics;

namespace RfidAccess.Server.Logging;

public sealed class RequestLoggingMiddleware(
    RequestDelegate next,
    ILogger<RequestLoggingMiddleware> logger)
{
    public async Task InvokeAsync(HttpContext context)
    {
        var stopwatch = Stopwatch.StartNew();
        try
        {
            await next(context);
        }
        finally
        {
            stopwatch.Stop();
            var statusCode = context.Response.StatusCode;
            var level = statusCode >= StatusCodes.Status400BadRequest
                ? LogLevel.Warning
                : IsQuiet(context.Request.Path) ? LogLevel.Debug : LogLevel.Information;
            logger.Log(
                level,
                "http {Method} {Path} {StatusCode} {ElapsedMs}ms",
                context.Request.Method,
                context.Request.Path.Value,
                statusCode,
                stopwatch.ElapsedMilliseconds);
        }
    }

    private static bool IsQuiet(PathString path)
    {
        return path.StartsWithSegments("/api/health")
            || path.StartsWithSegments("/api/device/commands")
            || path.StartsWithSegments("/api/device/access-list")
            || path.StartsWithSegments("/api/device/events")
            || path.StartsWithSegments("/api/access/check")
            || path.StartsWithSegments("/api/devices")
            || path.StartsWithSegments("/swagger");
    }
}
