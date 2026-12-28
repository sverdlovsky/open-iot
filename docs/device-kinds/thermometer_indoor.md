# Kind: thermometer_indoor

- Status: Documented; not required for MVP completion
- Hardware: ESP32-C3 + SHT40 on I2C (address `0x44`) with SDA on `SHT40_SDA_GPIO` (default `8`) and SCL on `SHT40_SCL_GPIO` (default `9`), using external pull-up resistors to 3.3 V
- Firmware: `firmware/thermometer_indoor/` (ESP-IDF)
- Transport security: plaintext in MVP; Mbed TLS with group key in the encryption feature

## Purpose

An indoor temperature and humidity sensor. It uses the same Node and telemetry pipeline as the outdoor thermometer and extends the same weather/temperature widget.

## Telemetry

On each measurement timer tick the device reads SHT40 and creates one packet:

```json
{
  "payload": {"t": 22.4, "h": 45},
  "cat": 1766481600000000
}
```

- The payload is a single dictionary with keys `t` and `h`.
- `t` is a JSON number in degrees Celsius with one decimal place (0.1 C precision), read from the SHT40 at high precision and rounded to the nearest tenth.
- `h` is a JSON number in relative humidity percent, rounded to the nearest percent and clamped to the `0` to `100` range.
- The Node reads the indoor widget value from the latest `payload.t` for `kind = 'thermometer_indoor'` and stores the dictionary without kind-specific validation.
- If an SHT40 read fails (I2C transfer error, CRC mismatch, or out-of-range value), no packet is appended on that tick. Enable debug logging on the `sht40` tag to inspect the raw measurement bytes when diagnosing wiring or sensor issues.
- Multiple readings while the Node is unreachable stay in the RAM queue as separate packets until the Node accepts them.
- `cat` is set from the device clock synchronized during `hello` and is a Unix timestamp in microseconds. There is no packet id or offset.

## State

The indoor thermometer has no required controllable parameters. Its metadata (`ip`, `name`, `kind`, `room`) is stored in the database and updated by `hello`. Device configuration lives in NVS; future calibration parameters must be documented here and in the device firmware.

## Health and direct API

- `GET /health` on port `80` returns `200` while the device is alive.
- The firmware opens the direct API listener on port `54545`. This kind has no direct requests or controllable parameters yet, so accepted connections are closed without a response until the device API contract defines requests.
- The weather widget reads stored indoor telemetry from the Node database, not from a direct snapshot.

## Provisioning

- `DEVICE_KIND=thermometer_indoor`.
- `SHT40_SDA_GPIO` and `SHT40_SCL_GPIO` select the ESP32-C3 I2C pins. Wiring uses external pull-up resistors from SDA and SCL to 3.3 V.
- Wi-Fi station settings come from `WIFI_SSID` and `WIFI_PASSWORD` in Kconfig (`idf.py menuconfig`).
- `NODE_IPV4` and `NODE_IPV6` compiled addresses are copied to NVS on first boot if NVS has no corresponding primary Node value. Either address may be empty; IPv6-only operation is supported when `NODE_IPV4` is empty.
- `IPV4` and `IPV6` optionally set static addresses. `USE_DHCP` controls listening for DHCPv4 and IPv6 RA/SLAAC; filling a static address disables the corresponding automatic configuration. `IPV4_NETMASK`, `IPV4_GATEWAY`, and `IPV6_GATEWAY` configure static routing for the corresponding address families.
- Configuration and primary Node settings live in NVS. Resetting NVS requires the separate NVS-clear firmware flow.
- Build with ESP-IDF for `esp32c3`: `idf.py set-target esp32c3`, configure the settings under `Open-IoT device settings`, then `idf.py build flash monitor`.
