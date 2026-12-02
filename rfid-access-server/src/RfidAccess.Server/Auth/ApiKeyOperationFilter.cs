using Microsoft.OpenApi;

using Swashbuckle.AspNetCore.SwaggerGen;

namespace RfidAccess.Server.Auth;

public sealed class ApiKeyOperationFilter : IOperationFilter
{
    public void Apply(OpenApiOperation operation, OperationFilterContext context)
    {
        var tags = operation.Tags?.Select(tag => tag.Name).ToHashSet() ?? [];
        var scheme = tags.Contains("Device")
            ? "DeviceKey"
            : tags.Contains("Operator")
                ? "AdminKey"
                : null;
        if (scheme is null)
        {
            return;
        }

        operation.Security =
        [
            new OpenApiSecurityRequirement
            {
                [new OpenApiSecuritySchemeReference(scheme, context.Document)] = [],
            },
        ];
    }
}