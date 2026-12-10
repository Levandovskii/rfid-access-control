using Microsoft.EntityFrameworkCore;
using Microsoft.OpenApi;

using RfidAccess.Server.Auth;
using RfidAccess.Server.Data;
using RfidAccess.Server.Endpoints;
using RfidAccess.Server.Logging;
using RfidAccess.Server.Services;
using RfidAccess.Server.Swagger;

var builder = WebApplication.CreateBuilder(args);

var connectionString = builder.Configuration.GetConnectionString("Default")
    ?? throw new InvalidOperationException("Connection string 'Default' is not configured.");

builder.Services.AddDbContext<AppDbContext>(options => options
    .UseNpgsql(connectionString)
    .UseSnakeCaseNamingConvention());
builder.Services.AddScoped<AccessService>();
builder.Services.AddScoped<AccessListService>();
builder.Services.AddScoped<CommandService>();
builder.Services.AddScoped<DeviceEventService>();
builder.Services.AddHostedService<AccessEventRetentionService>();
builder.Services.AddEndpointsApiExplorer();
builder.Services.AddSwaggerGen(options =>
{
    options.SwaggerDoc("v1", new OpenApiInfo
    {
        Title = "RFID Access Control API",
        Version = "v1",
        Description = "Сервер проверки доступа, журнала и удалённого открытия.",
    });
    options.AddSecurityDefinition("DeviceKey", new OpenApiSecurityScheme
    {
        Name = "X-Api-Key",
        In = ParameterLocation.Header,
        Type = SecuritySchemeType.ApiKey,
        Description = "Ключ устройства.",
    });
    options.AddSecurityDefinition("AdminKey", new OpenApiSecurityScheme
    {
        Name = "X-Admin-Key",
        In = ParameterLocation.Header,
        Type = SecuritySchemeType.ApiKey,
        Description = "Ключ оператора.",
    });
    options.OperationFilter<ApiKeyOperationFilter>();
    options.OperationFilter<ApiDocumentationOperationFilter>();
});

var app = builder.Build();

app.UseMiddleware<RequestLoggingMiddleware>();
app.UseSwagger();
app.UseSwaggerUI();

app.MapGet("/api/health", async (AppDbContext db, CancellationToken cancellationToken) =>
    {
        return await db.Database.CanConnectAsync(cancellationToken)
            ? Results.Ok(new { status = "ok" })
            : Results.Json(new { status = "unavailable" }, statusCode: StatusCodes.Status503ServiceUnavailable);
    })
    .WithTags("System")
    .Produces(StatusCodes.Status503ServiceUnavailable);

app.MapDeviceEndpoints();
app.MapOperatorEndpoints();

app.Run();

public partial class Program;