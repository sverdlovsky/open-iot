# Kind: thermometer_indoor

- Status: Documented; not required for MVP completion
- Hardware: ESP32-C3 + SHT40
- Firmware: `firmware/thermometer_indoor/` (ESP-IDF)
- Transport security: plaintext in MVP; Mbed TLS with group key in the encryption feature

## Purpose

An indoor temperature and humidity sensor. It uses the same Node and telemetry pipeline as the outdoor thermometer and extends the same weather/temperature widget.

## Telemetry

On each measurement timer tick the device reads SHT40 and creates one packet:

```json
{
  "payload": {"t": 22.4, "humidity": 45},
  "cat": 1766481600000000
}
```

- Temperature is sent under key `t`; humidity uses key `humidity`.
- The Node reads the indoor widget value from the latest `payload.t` for `kind = 'thermometer_indoor'`.
- The Node stores the dictionary without kind-specific validation.
- Offline readings stay in the RAM queue and retry with the shared device-to-Node protocol.
- `cat` is a Unix timestamp in microseconds.

## State

No required controllable parameters are defined yet. Metadata is stored in the database and updated by `hello`. Future configuration parameters must be documented here and in firmware.

## Health and direct API

- `GET /health` on port `80` returns `200` while the device is alive.
- Direct client traffic uses port `54545`; exact requests are defined with the device API contract.
- The web widget reads stored indoor telemetry from the Node database.

## Provisioning

- `DEVICE_KIND=thermometer_indoor`.
- `NODE_IPV4` or `NODE_IPV6` is compiled as the fallback and stored in NVS on first boot when NVS is empty.
- Configuration and primary Node settings live in NVS. Resetting NVS requires the separate NVS-clear firmware flow.
