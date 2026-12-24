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
  "id": "4",
  "payload": {"temperature": 22.4, "humidity": 45},
  "cat": 1766481600
}
```

- Temperature and humidity are sent in the same telemetry packet dictionary.
- Exact key names, units, precision, and optional fields are finalized with implementation and recorded here.
- The Node stores the dictionary without kind-specific validation.
- Offline readings stay in the RAM queue and retry with the shared device-to-Node protocol.

## State

No required controllable parameters are defined yet. The state dictionary may be empty (`{}`) and is persisted in NVS. Future parameters must be documented here and in firmware.

## Health and direct API

- `GET /health` on port `80` returns `200` while the device is alive.
- Direct client traffic uses port `54545`; exact requests are defined with the device API contract.
- The web widget reads stored indoor telemetry from the Node database.

## Provisioning

- `DEVICE_KIND=thermometer_indoor`.
- `PRIMARY_NODE` is compiled as the fallback and stored in NVS on first boot when NVS is empty.
- State and primary Node settings live in NVS. Resetting NVS requires the separate NVS-clear firmware flow.
