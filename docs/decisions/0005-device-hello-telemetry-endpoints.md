# ADR 0005: Device hello and telemetry endpoint contract

- Status: Superseded by ADR 0007 and ADR 0008
- Date: 2026-12-23

## Context

The API overview catalog and examples named the device endpoints `/v1/dev/hello` and `/v1/dev/telemetry`, while the device-to-server document used `/v1/devices/register` and `/v1/devices/{id}/heartbeat`. The docs also disagreed on the device API host and single-host path prefix. The device id had to be carried somewhere for telemetry, and the shared token could be sent in a header or query string.

## Decision

- Canonical device endpoints are `POST /v1/dev/hello` for registration and `POST /v1/dev/telemetry` for heartbeat with optional telemetry.
- The single-host device API base is `https://${DOMAIN}/api/dev`; the subdomain base is `https://dev.api.${DOMAIN}`.
- `POST /v1/dev/hello` uses the registration payload documented in `api/device-to-server.md`.
- `POST /v1/dev/telemetry` carries `id` in the JSON body; `telemetry` is an optional JSON object. A request with only `id` is a heartbeat without telemetry.
- The shared device token is sent only as `Authorization: Bearer <DEVICE_API_TOKEN>`, not in a query parameter.

## Consequences

- Device paths and host examples are consistent across the API, configuration, and deployment documents.
- Telemetry/heartbeat requests always have a JSON body so the device id has one unambiguous location.
- Query strings and access logs do not expose the shared device token.
- The endpoint shape is aligned with `ADR 0002` and does not change the Stage 1 authentication or presence model.
