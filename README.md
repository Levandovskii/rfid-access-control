# RFID Access Control Server

ASP.NET Core Minimal API for the RFID access control course project.

## Requirements

- .NET SDK 10
- PostgreSQL 18
- Database `rfid_access` owned by the current user

## Setup

```bash
createdb -U postgres -O "$USER" rfid_access
dotnet tool restore
dotnet user-secrets set "Admin:ApiKey" "dev-admin-key" --project src/RfidAccess.Server
dotnet ef database update --project src/RfidAccess.Server --startup-project src/RfidAccess.Server
dotnet run --project src/RfidAccess.Server
```

Swagger UI: <http://localhost:5155/swagger>

## Demo data

| Entity | Value |
| --- | --- |
| Device | `door-1` |
| Device key | `dev-key` |
| Admin key | set through user-secrets |
| Allowed card | `04A1B2C3` |
| Inactive card | `04DEADBE` |

## Endpoints

| Method | Path | Authentication |
| --- | --- | --- |
| `POST` | `/api/access/check` | `X-Api-Key` |
| `GET` | `/api/device/commands?deviceId=door-1` | `X-Api-Key` |
| `POST` | `/api/devices/door-1/open` | `X-Admin-Key` |
| `GET` | `/api/health` | none |

## Examples

```bash
curl -X POST http://localhost:5155/api/access/check \
  -H 'Content-Type: application/json' \
  -H 'X-Api-Key: dev-key' \
  -d '{"deviceId":"door-1","uid":"04A1B2C3"}'

curl 'http://localhost:5155/api/device/commands?deviceId=door-1' \
  -H 'X-Api-Key: dev-key'

curl -X POST http://localhost:5155/api/devices/door-1/open \
  -H 'Content-Type: application/json' \
  -H 'X-Admin-Key: dev-admin-key' \
  -d '{"durationMs":3000}'
```
