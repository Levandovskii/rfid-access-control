# RFID Access Control Server

ASP.NET Core Minimal API for the RFID access control course project.

## Requirements

- .NET SDK 10
- PostgreSQL 18
- Database `rfid_access` owned by the current user
- Database `rfid_access_test` for the integration tests

## Setup

```bash
createdb -U postgres -O "$USER" rfid_access
dotnet tool restore
dotnet user-secrets set "Admin:ApiKey" "$(openssl rand -hex 16)" --project src/RfidAccess.Server
dotnet ef database update --project src/RfidAccess.Server --startup-project src/RfidAccess.Server
createdb -U postgres -O "$USER" rfid_access_test
dotnet test
dotnet run --project src/RfidAccess.Server
```

`dotnet test` runs 22 tests; the database tests use `rfid_access_test`, drop and recreate its `public` schema on every run, and do not touch `rfid_access`.
Override the connection string with the `RFID_TEST_DB` variable, for example `Host=localhost;Database=rfid_access_test;Username=levandovski`.

The server listens on `0.0.0.0:5155` so the ESP32 can reach it over the local network.
On a shared network restrict port 5155 to the ESP32 address and rotate both keys; the demo uses plain HTTP.
In the firmware `Secrets.h` set `baseUrl` to the PC address, for example `http://192.168.1.10:5155`,
or set `mdnsHost` to the PC mDNS name and let the firmware resolve it.
The device and the server must be on the same local network.

Swagger UI: <http://localhost:5155/swagger>

## Demo data

| Entity | Value |
| --- | --- |
| Device | `door-1` |
| Device key | `<device-key>` from the firmware `include/Secrets.h` |
| Admin key | `<admin-key>` from user-secrets |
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
The list is limited to 256 cards; above that the endpoint answers 409 instead of truncating the list.

## Commands and retention

- A remote open command expires 30 seconds after it is enqueued.
- The device poll returns only pending, non-expired commands; an expired command is never issued.
- When a new open request arrives, an expired pending command is retired as issued and a fresh one is created.
- `AccessEventRetentionService` sweeps hourly and deletes access events and issued commands older than 24 hours.
- `Retention:Hours` in `appsettings.json` sets the retention period; zero or a negative value disables the sweep.

## Examples

```bash
curl -X POST http://localhost:5155/api/access/check \
  -H 'Content-Type: application/json' \
  -H 'X-Api-Key: <device-key>' \
  -d '{"deviceId":"door-1","uid":"1467808E"}'

curl 'http://localhost:5155/api/device/commands?deviceId=door-1' \
  -H 'X-Api-Key: <device-key>'

curl -X POST http://localhost:5155/api/devices/door-1/open \
  -H 'Content-Type: application/json' \
  -H 'X-Admin-Key: <admin-key>' \
  -d '{"durationMs":3000}'

curl 'http://localhost:5155/api/device/access-list' \
  -H 'X-Api-Key: <device-key>'

curl -X POST http://localhost:5155/api/device/events \
  -H 'Content-Type: application/json' \
  -H 'X-Api-Key: <device-key>' \
  -d '{"bootId":"0123456789abcdef","events":[{"eventId":1,"uid":"1467808E","decision":"allowed","reason":"local_allowed","uptimeMs":1000}]}'
```
