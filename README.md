# RFID Access Firmware

ESP32 firmware for the RFID access control course project.

## Build

```bash
cp firmware/include/Secrets.example.h firmware/include/Secrets.h
pio run
pio run -t upload
pio device monitor
```

PlatformIO project: `firmware/`. Toolchain: pioarduino, Arduino-ESP32 3.x, C++20.

## Architecture

Two FreeRTOS tasks:

- `controlTask` (core 1): RC522, lock, indicator, timers.
- `networkTask` (core 0): Wi-Fi, HTTP, command polling.

Queues carry fixed-size messages only:

- `AccessRequest` (control to network)
- `AccessResult` (network to control)
- `RemoteOpenCommand` (network to control)
- `NetworkStatus` (network to control, overwritten)

The network task may block on HTTP; the control task keeps updating the lock and indication.

## Behaviour

- A card request waits for the server up to 8 seconds.
- Allowed: lock opens for 3 seconds, green indication.
- Denied: red indication.
- No Wi-Fi or server error: error indication, lock stays closed.
- Remote open commands are polled every 2 seconds.
- Repeated open requests do not extend an already open lock.
- New cards are ignored while the lock is open.
