# RFID Access Firmware

ESP32 firmware for the RFID access control course project.

## Build

```bash
cp .env.example .env
# fill in the Wi-Fi credentials, server address and device key
pio run
pio run -t upload
pio device monitor
```

The monitor attaches to the running board and does not reset it.
Press `EN` after opening the monitor to see the boot log.

PlatformIO project: `rfid-access-firmware`. Toolchain: pioarduino, Arduino-ESP32 3.x, C++20.

## Configuration

`include/Secrets.h` is generated from `.env` by `scripts/generate_secrets.py` at build time.
`.env` and `Secrets.h` are ignored by git.

`RFID_SERVER_URL` is the fallback static URL.
When `RFID_MDNS_HOST` is set, the firmware resolves it on every Wi-Fi connection and every five minutes, and falls back to the static URL if resolution fails.

If mDNS resolution fails with `ip=0.0.0.0`, check the host's Wi-Fi TX checksum offload.
On `iwlwifi`, `ethtool -K <iface> tx-checksum-ipv4 off` fixes bad UDP checksums for multicast.

## Architecture

Two FreeRTOS tasks:

- `controlTask` (core 1): RC522, lock, indicator, timers.
- `networkTask` (core 0): Wi-Fi, HTTP, command polling.

Queues carry fixed-size messages only:

- `AccessRequest` (control to network)
- `AccessResult` (network to control)
- `RemoteOpenCommand` (network to control)

The Wi-Fi state is shared through an atomic flag rather than a queue.

The network task may block on HTTP; the control task keeps updating the lock and indication.

## Behaviour

- A card request waits for the server up to 8 seconds.
- Allowed: lock opens for 3 seconds, green indication.
- Denied: red indication.
- No Wi-Fi or server error: the offline cache decides; unknown card is denied, missing cache is an error.
- Remote open commands are polled every 2 seconds.
- Repeated open requests do not extend an already open lock.
- New cards are ignored while the lock is open.

## Offline mode

- The server sends SHA-256 hashes of the cards bound to this device.
- Up to 128 hashes are stored in two NVS slots with CRC32 and a content-derived version.
- The list is refreshed on connect and every 10 minutes; a failed refresh keeps the previous list.
- Offline events are kept in a 64-event RAM ring; the oldest event is dropped when full.
- Up to 10 events are uploaded per request after the connection returns.
- Offline events carry the boot id, event id and device uptime; the server records the receive time.
- Unconfirmed journal entries are lost on reboot.
