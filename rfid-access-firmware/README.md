# RFID Access Firmware

ESP32 firmware for the RFID access control course project.

## Build

```bash
cp include/Secrets.example.h include/Secrets.h
# fill in the Wi-Fi credentials, server address and device key
pio run
pio run -t upload
pio device monitor
```

The monitor attaches to the running board and does not reset it.
Press `EN` after opening the monitor to see the boot log.

The flash layout is defined in `partitions.csv`, not by the default table: NVS 64 KB, `app0`/`app1` 1.25 MB each, SPIFFS and coredump.
Before the first flash of this layout erase the old partition table, otherwise the device boots into a mismatched layout:

```bash
pio run -t erase
pio run -t upload
```

PlatformIO project: `rfid-access-firmware`. Toolchain: pioarduino, Arduino-ESP32 3.x, C++20.

## Tests

```bash
pio test -e native
```

11 tests run on the host and need no board: the cache blob format (header, CRC32, device binding) and the journal ring (insertion order, overflow, acknowledgement, boot id).
They use the `native` PlatformIO environment, which builds only the platform-independent sources.

## Configuration

`include/Secrets.h` is a local file ignored by git; copy `Secrets.example.h` and fill it in.
`SERVER.apiKey` must match the key whose SHA-256 hash the server stores for `door-1`; the `RotateDeviceKey` migration seeds the hash of the demo key, so any other value returns 401.

`baseUrl` is the fallback static URL.
When `mdnsHost` is set, the firmware resolves it on every Wi-Fi connection and every five minutes, and falls back to the static URL if resolution fails.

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
- A remote open command expires 30 seconds after it is enqueued; the device never receives an expired command and the lock stays closed.
- An open command is issued at most once.
- Repeated open requests do not extend an already open lock.
- New cards are ignored while the lock is open.
- The task watchdog restarts the board if a task does not finish its loop iteration within 10 seconds.

## Offline mode

- The server sends SHA-256 hashes of the cards bound to this device.
- Up to 256 hashes are stored in two NVS slots with CRC32 and a content-derived version.
- The slots live in the 64 KB NVS partition defined by `partitions.csv`; one slot is at most 8,268 bytes (76-byte header plus 256 hashes), so both fit easily.
- The list is refreshed on connect and every 10 minutes; a failed refresh keeps the previous list.
- Offline events are kept in a 64-event RAM ring; the oldest event is dropped when full.
- Up to 10 events are uploaded per request after the connection returns.
- Offline events carry the boot id, event id and device uptime; the server records the receive time.
- Unconfirmed journal entries are lost on reboot.
