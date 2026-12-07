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

The server listens on `0.0.0.0:5155` so the ESP32 can reach it over the local network.
In the firmware `.env` set `RFID_SERVER_URL` to the PC address, for example `http://192.168.1.10:5155`,
or set `RFID_MDNS_HOST` to the PC mDNS name and let the firmware resolve it.
The device and the server must be on the same local network.

Swagger UI: <http://localhost:5155/swagger>

## Demo data

| Entity | Value |
| --- | --- |
| Device | `door-1` |
| Device key | `dev-key` |
| Admin key | set through user-secrets |
| Allowed cards | `1467808E`, `AB672D54` |
| Inactive card | `04DEADBE` |
| Unknown card | `A9BDC1B9` |

## Endpoints

| Method | Path | Authentication |
| --- | --- | --- |
| `POST` | `/api/access/check` | `X-Api-Key` |
| `GET` | `/api/device/commands?deviceId=door-1` | `X-Api-Key` |
| `GET` | `/api/device/access-list` | `X-Api-Key` |
| `POST` | `/api/device/events` | `X-Api-Key` |
| `POST` | `/api/devices/door-1/open` | `X-Admin-Key` |
| `GET` | `/api/health` | none |

A card belongs to exactly one device. The access list contains only cards bound to the authenticated device.

## Examples

```bash
curl -X POST http://localhost:5155/api/access/check \
  -H 'Content-Type: application/json' \
  -H 'X-Api-Key: dev-key' \
  -d '{"deviceId":"door-1","uid":"1467808E"}'

curl 'http://localhost:5155/api/device/commands?deviceId=door-1' \
  -H 'X-Api-Key: dev-key'

curl -X POST http://localhost:5155/api/devices/door-1/open \
  -H 'Content-Type: application/json' \
  -H 'X-Admin-Key: dev-admin-key' \
  -d '{"durationMs":3000}'

curl 'http://localhost:5155/api/device/access-list' \
  -H 'X-Api-Key: dev-key'

curl -X POST http://localhost:5155/api/device/events \
  -H 'Content-Type: application/json' \
  -H 'X-Api-Key: dev-key' \
  -d '{"bootId":"0123456789abcdef","events":[{"eventId":1,"uid":"1467808E","decision":"allowed","reason":"local_allowed","uptimeMs":1000}]}'
```
