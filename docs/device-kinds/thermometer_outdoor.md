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
  "id": "12",
  "payload": {"temperature": 18.4},
  "cat": 1766481600
}
```

- The payload is a single dictionary with one key, `temperature`.
- `temperature` is a JSON number in degrees Celsius with one decimal place (0.1 C precision), read from the DS18B20 at 12-bit resolution and rounded to the nearest tenth. The value is stored in `Telemetry.payload` without Node-side kind validation.
- If a DS18B20 read fails (no presence pulse, CRC mismatch, or out-of-range value), no packet is appended on that tick.
- Multiple readings while the Node is unreachable stay in the RAM queue as separate packets until the Node accepts them.
- `cat` is set from the device clock synchronized during `hello`; the id is `telemetry_id_offset + local_counter` as decimal text, with the counter reset to `0` on each successful `hello`.

## State

The MVP outdoor thermometer has no required controllable parameters. Its state dictionary may be empty (`{}`) and is persisted in NVS like any other device state. Any future calibration or configuration parameters must be documented here and in the device firmware.

## Health and direct API

- `GET /health` on port `80` returns `200` while the device is alive.
- The firmware opens the direct API listener on port `54545`. This kind has no direct requests or controllable parameters in MVP, so accepted connections are closed without a response until the device API contract defines requests.
- The weather widget reads stored temperature from the Node database, not from a direct snapshot.

## Provisioning

- `DEVICE_KIND=thermometer_outdoor`.
- Wi-Fi station settings come from `WIFI_SSID` and `WIFI_PASSWORD` in Kconfig (`idf.py menuconfig`).
- `PRIMARY_NODE` compiled address is copied to NVS on first boot if NVS has no primary Node value.
- State (`{}` initially) and primary Node settings live in NVS. Resetting NVS requires the separate NVS-clear firmware flow.
- Build with ESP-IDF for `esp32c3`: `idf.py set-target esp32c3`, configure the settings under `Open-IoT device settings`, then `idf.py build flash monitor`.
