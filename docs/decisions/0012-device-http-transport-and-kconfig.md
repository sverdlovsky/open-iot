# ADR 0012: Device-to-Node HTTP transport and firmware Kconfig

- Status: Accepted
- Date: 2026-12-24

## Context

The device-to-Node protocol on port `45454` had agreed message fields but no concrete transport paths, headers, or framing. The firmware also needed build-time settings for Wi-Fi credentials and the DS18B20 GPIO that were not listed in the configuration documents. The queue behavior refers to a `200` response from the Node.

## Decision

- Devices use plain HTTP/1.1 over TCP on port `45454` with JSON bodies: `POST /hello` and `POST /telemetry`.
- HTTP `200` means success. The telemetry response body is ignored in MVP; any other status or transport failure leaves the queue intact.
- The `hello` response uses `time` for the Node Unix timestamp and `telemetry_id_offset` for the telemetry id offset. Both may be JSON numbers; the offset is also accepted as a decimal string.
- The telemetry request body is `{"device_id": <int>, "packets": [<packet>, ...]}` where each packet keeps the agreed `id`, `payload`, and `cat` shape.
- Measurement ids are decimal strings equal to `telemetry_id_offset + local_counter`. The local counter resets to `0` after each successful `hello`. The Node must return an offset greater than all previously used measurement ids for that device.
- ESP-IDF firmware settings are Kconfig options configured with `idf.py menuconfig`: `PRIMARY_NODE`, `DEVICE_ID`, `DEVICE_NAME`, `DEVICE_KIND`, `DEVICE_ROOM`, `WIFI_SSID`, `WIFI_PASSWORD`, `TELEMETRY_INTERVAL_SECONDS`, `TELEMETRY_QUEUE_MAX_ITEMS`, `USE_UDP`, and `DS18B20_GPIO`.
- For `thermometer_outdoor`, port `54545` is opened as a listener only; no direct requests are defined in MVP and accepted connections are closed until the device API contract exists.

## Consequences

- The Node network implementation can use an HTTP server for `/hello` and `/telemetry` on `45454`.
- Future group-key encryption can wrap the HTTP payload or replace the transport without changing the message fields.
- Wi-Fi credentials and hardware pin selection are compiled into each build instead of being provisioned at runtime.
- Direct device API requests on `54545` remain queued for definition.
