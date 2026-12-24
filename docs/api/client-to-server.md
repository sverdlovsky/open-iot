# Client-to-server API

These endpoints are called by the browser. Base URL is `https://api.${DOMAIN}`. Requests reach the API only after external authentication and must carry the injected `X-User-Email` header. The client does not send JWT validation details to this API and the API does not validate JWTs.

## GET /v1/devices

Returns metadata for devices linked to the authenticated user. It does not return state or current telemetry; the client obtains those directly from each device.

### Request

```http
GET https://api.example.com/v1/devices
X-User-Email: name@example.com
```

Email matching against `Users.email` is case-insensitive.

### Response

`200 OK`:

```json
{
  "devices": [
    {
      "id": 101,
      "ip": "192.168.1.42",
      "pub_key": "-----BEGIN PUBLIC KEY-----\n...\n-----END PUBLIC KEY-----",
      "name": "Hall thermometer",
      "kind": "thermometer",
      "room": "Hall",
      "last_seen": "2026-12-22T12:00:00Z",
      "online": true
    }
  ]
}
```

| Field | Type | Meaning |
| --- | --- | --- |
| `id` | integer | Device id. |
| `ip` | string | Device-reported IPv4 address used for direct client requests. |
| `pub_key` | string | Device public key used to validate the direct TLS certificate. |
| `name` | string | Display name. |
| `kind` | string | Device kind selecting interpretation and UI modal. |
| `room` | string or null | Room grouping label. |
| `last_seen` | RFC 3339 string or null | Last registration/heartbeat time from presence storage. Null when unknown, for example after an in-memory server restart. |
| `online` | boolean | True when `last_seen` is within `DEVICE_OFFLINE_TIMEOUT_SECONDS`. |

Only metadata is returned here. `state` and `telemetry` come from the direct device snapshot endpoint in [client-to-device.md](client-to-device.md). `last_seen` and `online` are presence metadata and are needed for the frontend's red/blue/gray/green status computation.

When there are no linked devices, return an empty `devices` array. Ordering is not part of the contract unless added later.

### Behavior

- Resolve the user by the upstream email header.
- Return only devices with a matching `Device_User_Links` row.
- Do not expose devices owned by other users.
- Presence values come from memory or Redis; they are not stored in PostgreSQL.
- The frontend manually refreshes this data in Stage 1. Automatic periodic refresh is future work.

### Errors

- `401` missing `X-User-Email` header.
- `500` internal failure.

## Related flows

After receiving metadata, the frontend probes each device directly. A failed direct request for an online device produces the blue status; a stale heartbeat produces red before probing. See [state-and-presence.md](../architecture/state-and-presence.md).
