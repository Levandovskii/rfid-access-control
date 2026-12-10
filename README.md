# RFID access control course project

Устройство контроля доступа на базе RFID/NFC с удалённым управлением.
Репозиторий объединяет прошивку ESP32, сервер ASP.NET Core, пояснительную записку Typst и электрические схемы.

## Состав репозитория

```text
report/                  пояснительная записка Typst
rfid-access-firmware/    PlatformIO-проект ESP32
rfid-access-server/      ASP.NET Core Minimal API
schemes/                 электрические схемы и ведомость документов
.github/workflows/       сборка записки и загрузка документов
```

## Архитектура

Прошивка разделена на две задачи FreeRTOS.
Задача управления обслуживает RC522, замок, светодиоды и зуммер; сетевая задача выполняет Wi-Fi-обмен, HTTP-запросы, синхронизацию списка доступа и отправку офлайн-журнала.
Задачи обмениваются сообщениями фиксированного размера через очереди.

Сервер хранит пользователей, карты, устройства, события и команды в PostgreSQL.
Доступ проверяется по ключу устройства `X-Api-Key`; удалённое открытие — по отдельному ключу оператора `X-Admin-Key`.
Серверные операции описаны в Swagger.

Список автономного доступа ограничен 256 картами; при превышении сервер отвечает кодом 409.
Команды удалённого открытия действуют 30 с и после истечения срока устройству не выдаются.
Фоновая служба раз в час удаляет события журнала и выданные команды старше 24 ч; срок задаётся параметром `Retention:Hours`.

Прошивка следит за обеими задачами сторожевым таймером с тайм-аутом 10 с и перезагружает плату, если цикл не завершился.
Разметка flash задана файлом `partitions.csv`: под NVS отведено 64 КБ, под каждый из двух образов приложения — по 1,25 МБ.

## Требования

- .NET SDK 10
- PostgreSQL 18
- PlatformIO с платформой pioarduino
- Typst 0.15.1 и пакет `typo-stp` 0.2.1
- Шрифты Times New Roman, Courier New, TeX Gyre Termes Math для сборки записки

## Сборка

### Пояснительная записка

```bash
cd report
typst compile --root ../ main.typ main.pdf
```

### Прошивка

```bash
cd rfid-access-firmware
cp include/Secrets.example.h include/Secrets.h
# заполнить Secrets.h: Wi-Fi, baseUrl или mdnsHost, deviceId, apiKey
pio run
pio run -t upload
pio device monitor
```

`include/Secrets.h` не входит в git; в репозитории есть `Secrets.example.h`.
Wi-Fi, `deviceId`, `apiKey` и адрес сервера задаются в `Secrets.h`.
Ключ устройства хранится только в локальном `include/Secrets.h`; ключ оператора — в user-secrets сервера.
Первая прошивка с новой разметкой flash требует предварительной очистки: `pio run -t erase`.
Адрес сервера — `baseUrl` (резервный статический адрес) или `mdnsHost` с `port`;
при подключении к Wi-Fi прошивка разрешает mDNS-имя и повторяет разрешение раз в пять минут.
Тесты прошивки выполняются на хосте без платы командой `pio test -e native` (11 тестов).

### Сервер

```bash
createdb -U postgres -O "$USER" rfid_access
cd rfid-access-server
dotnet tool restore
dotnet user-secrets set "Admin:ApiKey" "$(openssl rand -hex 16)" --project src/RfidAccess.Server
dotnet ef database update --project src/RfidAccess.Server --startup-project src/RfidAccess.Server
createdb -U postgres -O "$USER" rfid_access_test
dotnet test
dotnet run --project src/RfidAccess.Server
```

`Admin:ApiKey` — произвольная строка для заголовка `X-Admin-Key`, не GitHub-токен и не ключ устройства.
Ключ оператора хранится в user-secrets и не попадает в репозиторий.
Сервер слушает `0.0.0.0:5155`; Swagger доступен по адресу `http://localhost:5155/swagger`.
Строка подключения находится в `src/RfidAccess.Server/appsettings.json` и рассчитана на пользователя `levandovski`.

Отдельная база `rfid_access_test` нужна для интеграционных тестов: `dotnet test` выполняет 22 теста и пересоздаёт схему в этой базе.
Имя базы переопределяется переменной окружения `RFID_TEST_DB`, например `Host=localhost;Database=rfid_access_test;Username=levandovski`.

## Демонстрационные данные

| Параметр | Значение |
| --- | --- |
| Устройство | `door-1` |
| Ключ устройства | `<device-key>` из `include/Secrets.h` |
| Ключ оператора | `<admin-key>` из user-secrets |
| Разрешённые карты | `1467808E`, `AB672D54` |
| Неактивная карта | `04DEADBE` |
| Неизвестная карта | `A9BDC1B9` |

Реальные значения ключей в репозитории не хранятся: демонстрационные ключи заменены заполнителями.
Без `Admin:ApiKey` эндпоинт открытия возвращает 503.

## API

| Метод | Путь | Ключ |
| --- | --- | --- |
| `POST` | `/api/access/check` | `X-Api-Key` |
| `GET` | `/api/device/commands` | `X-Api-Key` |
| `GET` | `/api/device/access-list` | `X-Api-Key` |
| `POST` | `/api/device/events` | `X-Api-Key` |
| `POST` | `/api/devices/{deviceId}/open` | `X-Admin-Key` |
| `GET` | `/api/health` | — |

## Swagger UI

Swagger UI используется для проверки API, а не как полноценная админ-панель.
Оператор авторизуется ключом `AdminKey` и вызывает `POST /api/devices/door-1/open`.
Управление пользователями, картами и устройствами через Swagger не реализовано.

## Ограничения

HTTP без TLS, идентификация по клонируемому UID, отсутствие датчика двери, однократная выдача команд без повторной доставки, неограниченный срок действия автономного кэша, потеря неотправленного журнала при перезагрузке.
Сервер слушает `0.0.0.0:5155`; в общей сети ограничьте порт IP платы и смените ключи. В демо TLS не используется.
Подробности — в разделе 5 пояснительной записки: `report/document/software-development.typ`.
