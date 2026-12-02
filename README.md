# RFID access control course project

Данный курсовой проект представляет устройство контроля доступа на базе RFID/NFC с удалённым управлением.
Состав репозиторий прошивка ESP32, сервер ASP.NET Core, пояснительная записка Typst, чертежи и материалы кафедры.

## Состав репозитория

```text
report/                  пояснительная записка
rfid-access-firmware/    PlatformIO-проект ESP32
rfid-access-server/      ASP.NET Core Minimal API
schemes/                 Электрические схемы и ведомость документов в Visio и PDF
theoretics/              методические материалы
```

## Требования

- .NET SDK 10
- PostgreSQL 18
- PlatformIO с платформой pioarduino
- (Для сборки записки:  Typst 0.15.1 и пакет `typo-stp` 0.2.1; Шрифты Times New Roman, Courier New, TeX Gyre Termes Math).

## Сборка пояснительной записки

```bash
cd report
typst compile --root ../ main.typ main.pdf
```

## Прошивка

```bash
cd rfid-access-firmware
test -f include/Secrets.h || cp include/Secrets.example.h include/Secrets.h
# локальные Wi-Fi, baseUrl, deviceId и apiKey
pio run
pio run -t upload
pio device monitor
```

Адрес сервера задаётся в `baseUrl`, например `http://192.168.100.216:5155`.

## Сервер

```bash
createdb -U postgres -O "$USER" rfid_access
cd rfid-access-server
dotnet tool restore
dotnet user-secrets set "Admin:ApiKey" "dev-admin-key" --project src/RfidAccess.Server
dotnet ef database update --project src/RfidAccess.Server --startup-project src/RfidAccess.Server
dotnet test
dotnet run --project src/RfidAccess.Server
```

`Admin:ApiKey` — произвольная строка для заголовка `X-Admin-Key`, а не GitHub-токен и не ключ устройства.
Для локального демо достаточно `dev-admin-key`; для реального использования задайте случайную строку.

Сервер слушает `0.0.0.0:5155`. Swagger: `http://localhost:5155/swagger`.
Строка подключения находится в `src/RfidAccess.Server/appsettings.json`; при другом пользователе PostgreSQL её нужно изменить.

## Демонстрационные данные

| Параметр | Значение |
| --- | --- |
| Устройство | `door-1` |
| Ключ устройства | `dev-key` |
| Разрешённые карты | `1467808E`, `AB672D54` |
| Неактивная карта | `04DEADBE` |
| Неизвестная карта | `A9BDC1B9` |

Ключ оператора в репозитории не хранится. Без `Admin:ApiKey` эндпоинт открытия возвращает 503.

## API

| Метод  | Путь                           | Ключ          |
| ------ | ------------------------------ | ------------- |
| `POST` | `/api/access/check`            | `X-Api-Key`   |
| `GET`  | `/api/device/commands`         | `X-Api-Key`   |
| `GET`  | `/api/device/access-list`      | `X-Api-Key`   |
| `POST` | `/api/device/events`           | `X-Api-Key`   |
| `POST` | `/api/devices/{deviceId}/open` | `X-Admin-Key` |
| `GET`  | `/api/health`                  | —             |

## Swagger UI

Swagger UI — средство проверки API, а не полноценная админ-панель.
Оператор авторизуется ключом `AdminKey` и вызывает `POST /api/devices/door-1/open`.
Управление пользователями, картами и устройствами через Swagger не реализовано.

## Google Drive

Загрузка выполняется workflow `.github/workflows/upload-docs.yml` через Google Drive API v3.
Нужны секреты репозитория:

- `GDRIVE_SERVICE_ACCOUNT_JSON` — JSON сервисного аккаунта Google Cloud;
- `GDRIVE_FOLDER_ID` — `1QCrAFRSNnBv85SRz1F5q6HOoPcOCuiig`.

В Google Cloud включите Drive API, создайте сервисный аккаунт и ключ JSON.
Папку Drive откройте для email сервисного аккаунта с правом редактора.
Workflow собирает `report/main.pdf`, загружает его как `Пояснительная записка.pdf` и PDF из `schemes/` при изменениях в `report/` или `schemes/`, либо вручную через `workflow_dispatch`.

## Ограничения

HTTP без TLS, идентификация по клонируемому UID, отсутствие датчика двери, однократная выдача команд без повторной доставки, неограниченный срок действия автономного кэша, потеря неотправленного журнала при перезагрузке.
Для большей информации читайте раздел 5 в пояснительной записке: `report/document/software-development.typ`
