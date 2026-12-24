# API overview

The server exposes two independently authenticated API surfaces, and devices expose their own direct API. They do not share middleware or authentication.

## API surfaces and hosts

| Surface | Caller | Base URL |
| --- | --- | --- |
| Client API | Browser with upstream-authenticated user | `https://api.${DOMAIN}/v1` |
| Device API, single-host mode | Device firmware | `https://${DOMAIN}/api/dev` |
| Device API, subdomain mode | Device firmware | `https://dev.api.${DOMAIN}` |
| Direct device API | Browser to device | `https://{device.ip}` |

Device mode is selected by `DEVICE_API_USE_SUBDOMAIN` and defaults to single-host mode. Firmware receives the complete server base URL in `SERVER_URL`, including the `/api/dev` prefix when needed. Every documented path below starts after that base URL.

The direct device API is implemented by each device's own HTTPS server. The server does not proxy it.

## Versioning

All API paths include an explicit major version segment, currently `/v1`:

```text
https://api.example.com/v1/devices
https://dev.api.example.com/v1/dev/hello
https://example.com/api/dev/v1/dev/hello
```

Path versioning is visible and simple to route and document. A breaking change to request/response shape or semantics introduces `/v2`; existing clients keep using `/v1` during migration. Backward-compatible additions, such as a new optional response field, can stay in `/v1`. This avoids relying on headers or content negotiation for version selection. Versioning is a wire-contract tool, not a feature flag: all Stage 1 endpoints are `v1`.

## Authentication

- **Client API:** every request is expected to reach the API after the external auth service validated the user and injected `X-User-Email`. The API does not validate JWTs. Missing header is rejected with `401`. See [security.md](../architecture/security.md).
- **Device API:** every request must include `Authorization: Bearer <DEVICE_API_TOKEN>`. The token is passed only in the request header, never in the query string, so it does not leak into access logs or URLs. The same token covers registration, heartbeats, and telemetry.
- **Direct device API:** the client connects over HTTPS and validates the device certificate against `pub_key` received from the server. There is no bearer token in direct requests.

## Conventions

- Request and response bodies are JSON (`application/json`) unless noted otherwise. Empty responses have no body.
- Timestamps are RFC 3339 strings in UTC, for example `2026-12-22T12:00:00Z`.
- Device ids are integers. Device ids are assigned before flashing.
- Field names use `snake_case`.
- There is no state or current telemetry on the server. Client APIs return metadata only; direct device APIs return `state` and `telemetry`.
- Telemetry is the canonical name for a measurement dictionary in requests, responses, database storage, and documentation.
- Errors use one envelope:

```json
{
  "error": {
    "code": "invalid_request",
    "message": "Human-readable description"
  }
}
```

Typical status codes: `400` invalid input, `401` missing/invalid credentials, `404` unknown device, `413` telemetry payload too large, `429` telemetry too frequent, `500` internal failure. Error codes currently used include `invalid_request`, `unauthorized`, `hello_required`, `telemetry_too_large`, `telemetry_too_frequent`, and `internal_error`.

## Endpoint catalog

### Server

| Method | Path | Surface | Auth | Document |
| --- | --- | --- | --- | --- |
| `POST` | `/v1/dev/hello` | Device API | Shared device token | [device-to-server.md](device-to-server.md#post-v1devhello) |
| `POST` | `/v1/dev/telemetry` | Device API | Shared device token | [device-to-server.md](device-to-server.md#post-v1devtelemetry) |
| `GET` | `/v1/devices` | Client API | Upstream `X-User-Email` | [client-to-server.md](client-to-server.md#get-v1devices) |

### Devices

| Method | Path | Surface | Auth | Document |
| --- | --- | --- | --- | --- |
| `GET` | `/v1/snapshot` | Direct device | Device public key / TLS | [client-to-device.md](client-to-device.md#get-v1snapshot) |
| `PATCH` | `/v1/state` | Direct device | Device public key / TLS | [client-to-device.md](client-to-device.md#patch-v1state) |

There is no separate heartbeat-only endpoint in Stage 1. The telemetry endpoint doubles as the heartbeat endpoint: a request with only `id` refreshes presence, while a request with `telemetry` refreshes presence and stores one measurement packet. A future non-empty telemetry/heartbeat response is reserved for remote control and is not part of the current contract.

## Side effects and idempotency

- Registration (`/v1/dev/hello`) is an upsert by device id.
- Telemetry/heartbeat requests are safe to repeat; they refresh presence. Repeating a request with the same `telemetry` inserts duplicate rows because there is no deduplication.
- Client device listing is read-only.
- Direct state updates are last-write-wins and have no server-side transaction or queue.
- Failed device requests do not cause local retry buffering; devices follow their normal schedule.
