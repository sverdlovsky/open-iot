# Kind: thermometer_outdoor

- Status: MVP completion path
- Hardware: ESP32-C3 + DS18B20 on GPIO `DS18B20_GPIO` (default `4`) with an external 4.7 kOhm pull-up to 3.3 V
- Firmware: `firmware/thermometer_outdoor/` (ESP-IDF)
- Transport security: plaintext in MVP; Mbed TLS with group key in the encryption feature

## Purpose

An outdoor temperature sensor. This is the device required to complete the MVP: it sends temperature to a Node, the Node stores it in SQLite, and the web weather widget displays the temperature from the database.

## Telemetry

On each measurement timer tick the device reads DS18B20 and creates one packet:

```json
{
  "payload": {"t": 18.4},
  "cat": 1766481600000000
}
```

- The payload is a single dictionary with one key, `t`.
- `t` is a JSON number in degrees Celsius with one decimal place (0.1 C precision), read from the DS18B20 at 12-bit resolution and rounded to the nearest tenth. The value is stored in `Telemetry.payload` without Node-side kind validation.
- If a DS18B20 read fails (no presence pulse, CRC mismatch, or out-of-range value), no packet is appended on that tick. Enable debug logging on the `ds18b20` tag to inspect the raw scratchpad bytes and configuration register when diagnosing wiring or sensor issues.
- Multiple readings while the Node is unreachable stay in the RAM queue as separate packets until the Node accepts them.
- `cat` is set from the device clock synchronized during `hello` and is a Unix timestamp in microseconds. There is no packet id or offset.

## State

The MVP outdoor thermometer has no required controllable parameters. Its metadata (`ip`, `name`, `kind`, `room`) is stored in the database and updated by `hello`. Device configuration lives in NVS; future calibration parameters must be documented here and in the device firmware.

## Health and direct API

- `GET /health` on port `80` returns `200` while the device is alive.
- The firmware opens the direct API listener on port `54545`. This kind has no direct requests or controllable parameters in MVP, so accepted connections are closed without a response until the device API contract defines requests.
- The weather widget reads stored temperature from the Node database, not from a direct snapshot.

## Provisioning

- `DEVICE_KIND=thermometer_outdoor`.
- Wi-Fi station settings come from `WIFI_SSID` and `WIFI_PASSWORD` in Kconfig (`idf.py menuconfig`).
- `NODE_IPV4` and `NODE_IPV6` compiled addresses are copied to NVS on first boot if NVS has no corresponding primary Node value. Either address may be empty; IPv6-only operation is supported when `NODE_IPV4` is empty.
- `IPV4` and `IPV6` optionally set static addresses. `USE_DHCP` controls listening for DHCPv4 and IPv6 RA/SLAAC; filling a static address disables the corresponding automatic configuration. `IPV4_NETMASK`, `IPV4_GATEWAY`, and `IPV6_GATEWAY` configure static routing for the corresponding address families.
- Configuration and primary Node settings live in NVS. Resetting NVS requires the separate NVS-clear firmware flow.
- Build with ESP-IDF for `esp32c3`: `idf.py set-target esp32c3`, configure the settings under `Open-IoT device settings`, then `idf.py build flash monitor`.
