using Microsoft.OpenApi;

using Swashbuckle.AspNetCore.SwaggerGen;

namespace RfidAccess.Server.Swagger;

public sealed class ApiDocumentationOperationFilter : IOperationFilter
{
    public void Apply(OpenApiOperation operation, OperationFilterContext context)
    {
        var path = context.ApiDescription.RelativePath?.Trim('/') ?? string.Empty;
        var method = context.ApiDescription.HttpMethod?.ToUpperInvariant() ?? string.Empty;
        var route = $"{method} /{path}";

        switch (route)
        {
            case "POST /api/access/check":
                operation.Summary = "Проверка доступа по UID";
                operation.Description =
                    "Проверяет активную карту, её владельца и привязку к устройству, затем записывает событие.";
                operation.RequestBody?.Description = "Идентификатор устройства и UID метки.";
                SetResponse(operation, "200", "Решение: allowed=true или allowed=false.");
                SetResponse(operation, "400", "Неверный deviceId или UID.");
                SetResponse(operation, "401", "Неверный ключ устройства.");
                break;

            case "GET /api/device/commands":
                operation.Summary = "Получение команды устройства";
                operation.Description =
                    "Выдаёт одну ожидающую команду и помечает её выданной. При отсутствии команд — 204.";
                SetParameter(operation, "deviceId", "Идентификатор устройства.");
                SetResponse(operation, "200", "Выданная команда открытия.");
                SetResponse(operation, "204", "Ожидающих команд нет.");
                SetResponse(operation, "401", "Неверный ключ устройства.");
                break;

            case "GET /api/device/access-list":
                operation.Summary = "Список хэшей для автономного режима";
                operation.Description =
                    "Возвращает версию и отсортированные хэши активных карт устройства. При совпадении версии — 204.";
                SetParameter(operation, "currentVersion", "Текущая версия списка на устройстве.");
                SetResponse(operation, "200", "Версия списка и хэши UID.");
                SetResponse(operation, "204", "Версия не изменилась.");
                SetResponse(operation, "401", "Неверный ключ устройства.");
                SetResponse(operation, "409", "Список превышает 128 карт.");
                break;

            case "POST /api/device/events":
                operation.Summary = "Приём пакета офлайн-событий";
                operation.Description =
                    "Принимает от 1 до 10 событий. Повтор с тем же bootId и eventId не создаёт дубликатов.";
                operation.RequestBody?.Description = "Идентификатор загрузки и массив событий.";
                SetResponse(operation, "200", "Количество принятых и повторных событий.");
                SetResponse(operation, "400", "Неверный формат пакета.");
                SetResponse(operation, "401", "Неверный ключ устройства.");
                SetResponse(operation, "409", "Конфликт eventId с другими данными.");
                break;

            case "POST /api/devices/{deviceId}/open":
                operation.Summary = "Удалённое открытие устройства";
                operation.Description =
                    "Ставит в очередь команду открытия. Повторный запрос возвращает уже ожидающую команду.";
                SetParameter(operation, "deviceId", "Идентификатор устройства.");
                operation.RequestBody?.Description = "Длительность открытия в миллисекундах.";
                SetResponse(operation, "200", "Созданная или уже ожидающая команда.");
                SetResponse(operation, "400", "Длительность вне диапазона 100–10000 мс.");
                SetResponse(operation, "401", "Неверный ключ оператора.");
                SetResponse(operation, "404", "Устройство не найдено.");
                SetResponse(operation, "503", "Ключ оператора не настроен.");
                break;

            case "GET /api/health":
                operation.Summary = "Проверка доступности сервера";
                operation.Description = "Проверяет соединение с PostgreSQL.";
                SetResponse(operation, "200", "Сервер и база данных доступны.");
                SetResponse(operation, "503", "База данных недоступна.");
                break;
        }
    }

    private static void SetParameter(OpenApiOperation operation, string name, string description)
    {
        var parameter = operation.Parameters?.FirstOrDefault(item => item.Name == name);
        if (parameter is not null)
        {
            parameter.Description = description;
        }
    }

    private static void SetResponse(OpenApiOperation operation, string statusCode, string description)
    {
        if (operation.Responses is not null
            && operation.Responses.TryGetValue(statusCode, out var response)
            && response is not null)
        {
            response.Description = description;
        }
    }
}