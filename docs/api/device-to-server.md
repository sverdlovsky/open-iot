# Device-to-server API

These endpoints are called by device firmware. Base URL is `SERVER_URL`: the single-host form `https://${DOMAIN}/api/dev` or the subdomain form `https://dev.api.${DOMAIN}`.

Every request requires:

```http
Authorization: Bearer <DEVICE_API_TOKEN>
```

The shared token is sent only in the `Authorization` header. It is never accepted from or placed in a query parameter. It is the only device authentication in Stage 1.

## POST /v1/dev/hello

Registers a device or updates an already known device. The device sends the same request on every boot; the server decides by `id` whether to insert or update.

### Request

```json
{
  "id": 101,
  "ip": "192.168.1.42",
  "pub_key": "-----BEGIN PUBLIC KEY-----\n...\n-----END PUBLIC KEY-----",
  "owner_email": "name@example.com",
  "name": "Hall thermometer",
  "kind": "thermometer",
  "room": "Hall"
}
```

| Field | Type | Required | Meaning |
| --- | --- | --- | --- |
| `id` | integer | yes | Factory-assigned device id. |
| `ip` | string | yes | IPv4 address reported by the device for direct client access. |
| `pub_key` | string | yes | Device public key in the agreed encoding (PEM or equivalent documented by device implementation). |
| `owner_email` | string | yes | Owner email used when creating ownership for a new device. |
| `name` | string | yes | Display name. |
| `kind` | string | yes | Free-form kind string. |
| `room` | string or null | no | Room grouping label. |

### Behavior

- Authenticate the shared device token.
- If `id` is new: insert the device, find or create the user for `owner_email`, create an `owner` link, and update presence.
- If `id` exists: update `ip`, `pub_key`, `name`, `kind`, and `room`; preserve existing ownership links; update presence.
- Do not create a user without a device link.
- `pub_key` is returned to authorized clients later and is used to validate the device certificate.
- Registration counts as activity for presence, so a freshly booted device is online without waiting for its first separate heartbeat.
- Unknown JSON fields are ignored in Stage 1.

### Response

`200 OK` with empty body.

### Errors

- `400` invalid JSON or missing/invalid fields.
- `401` missing or invalid device token.
- `500` internal failure.

See [API overview](README.md#conventions) for the error envelope.

## POST /v1/dev/telemetry

Periodic liveness request that may also carry telemetry. Every Nth heartbeat includes telemetry. The endpoint therefore serves both heartbeat/presence and telemetry ingestion; the device id is carried in the JSON body rather than the path.

### Request

Heartbeat only (no telemetry):

```json
{
  "id": 101
}
```

Heartbeat with telemetry:

```json
{
  "id": 101,
  "telemetry": {
    "temperature": 22.4,
    "humidity": 45
  }
}
```

```http
POST /v1/dev/telemetry
Authorization: Bearer <DEVICE_API_TOKEN>
```

| Field | Type | Required | Meaning |
| --- | --- | --- | --- |
| `id` | integer | yes | Id of an existing device. The request does not create devices. |
| `telemetry` | JSON object | no | Dictionary of measurements. Omitted or null means heartbeat only. |

- The `id` must identify an existing device. A heartbeat does not create devices.
- `telemetry`, when present, is an arbitrary JSON object (dictionary of measurements). Unknown fields inside it are accepted.
- The device does not buffer or retry in centralized mode. It continues on schedule even if requests fail.

### Behavior

1. Authenticate the token.
2. Update presence for every request, including a request whose telemetry is later rejected.
3. Store the request through the `device_telemetry` PostgreSQL function. The function inserts one `Telemetry` row with the payload when `telemetry` is present; the `cat` column uses its `now()` default. Nothing from the payload is interpreted in Stage 1.
4. If the device id is unknown, the function fails and the API returns `404` with error code `hello_required`. The device must send `POST /v1/dev/hello` again before retrying telemetry.
5. If telemetry is too large or arrives too frequently, reject the telemetry with `413` or `429` after recording presence; the device ignores the failure. Presence handling is described in [telemetry.md](../database/telemetry.md) and [state-and-presence.md](../architecture/state-and-presence.md).
6. Return an empty `200` response in Stage 1. A future Stage may return a control payload here; see [roadmap.md](../architecture/roadmap.md).

### Timing and limits

- Device sends every `HEARTBEAT_INTERVAL_SECONDS` (default 60).
- Telemetry every `TELEMETRY_EVERY_N_HEARTBEATS` (default 5).
- Maximum telemetry size: `MAX_TELEMETRY_BYTES` (default 4096).
- Minimum interval between accepted telemetry packets from one device: `TELEMETRY_MIN_INTERVAL_SECONDS` (default 60).
- Presence and the last accepted telemetry timestamp are stored in process memory, or in Redis when `REDIS_URL` is set.

### Response

`200 OK` with empty body.

### Errors

- `400` invalid JSON/body shape.
- `401` missing or invalid device token.
- `404` unknown device id, with code `hello_required`; the device should send `/v1/dev/hello` again.
- `413` telemetry payload exceeds size limit.
- `429` telemetry submitted too frequently.
- `500` internal failure.

## Transport

Stage 1 supports HTTPS over TCP only. `USE_UDP=true` must fail fast/panic and is not a hidden fallback. UDP is future work.
