# Direct client-to-device API

Devices run a small HTTPS server for direct access. The browser uses the device `ip` and the device HTTPS port from server metadata, and validates the device self-signed certificate against `pub_key`.

Base URL:

```text
https://{device.ip}:${DEVICE_HTTPS_PORT}
```

`DEVICE_HTTPS_PORT` defaults to `443`. This port/address convention is provisional; see [security.md](../architecture/security.md) and [roadmap.md](../architecture/roadmap.md).

All requests have the same envelope regardless of kind. Interpretation of the dictionaries inside depends on the device `kind`.

## GET /v1/snapshot

Requests an immediate snapshot from the device. This is the common probe used when the client loads or refreshes the page and when the weather widget requests thermometer readings.

### Request

```http
GET https://192.168.1.42:443/v1/snapshot
```

No device id is sent. The intended access gate is successful certificate validation against the public key supplied by the server.

### Response

`200 OK`:

```json
{
  "state": {},
  "telemetry": {
    "temperature": 22.4,
    "humidity": 45
  }
}
```

| Field | Type | Meaning |
| --- | --- | --- |
| `state` | JSON object | Complete dictionary of control parameters held by the device. Empty or `{}` when the kind has no parameters. |
| `telemetry` | JSON object | Measurements taken immediately at request time, in the same dictionary format stored by the server. |

- Measurements are taken now and returned as plain telemetry values, not wrapped in a server telemetry packet.
- The response does not contain database ids or server timestamps.
- `state` is stored only on the device. The server never receives this snapshot.
- Kind-specific keys are documented under `docs/device-kinds/`.

## PATCH /v1/state

Updates device state parameters directly. Used for actions such as power on/off, changing color, or changing target values depending on kind.

### Request

```json
{
  "state": {
    "power": "on"
  }
}
```

The path update is applied to the device's state. Keys omitted from the document are left unchanged. The exact accepted keys and value types are kind-specific.

### Behavior

- The device applies the partial update to its local state and returns `200` to every valid concurrent request. There is no optimistic locking; the last write wins.
- State parameters are only stored in device memory or persistent storage, never on the server.
- State is requested by clients together with telemetry on the first snapshot. There is no server-side cache.
- After a direct change, another client sees the new state only after another snapshot/refresh. Automatic synchronization is future work.

### Response

`200 OK` with the updated full state:

```json
{
  "state": {
    "power": "on"
  }
}
```

### Errors

`400` invalid body or unsupported parameter value, `405` unsupported method, `500` device-side failure. Exact kind-specific validation errors can be added when each kind is implemented.

## Reachability and frontend status

- If the request fails due to network reachability while the server reports the device online, the frontend displays blue.
- If the server reports the device offline, the frontend displays red without treating direct failure as blue.
- If the request succeeds, `state` determines gray (off) or green (on), depending on kind.
- The server does not participate in direct requests and cannot determine their success.

## Security and browser constraints

- The device certificate is self-signed and validated against `pub_key`. Browsers may reject self-signed certificates or mixed-content connections from an HTTPS frontend; this is an accepted provisional risk tracked in the roadmap and security documents.
- HTTPS authenticates the device to the client; it does not authenticate the client to the device. No mutual authentication or pairing exists in Stage 1.
- Direct control works only when the client has network reachability. NAT traversal, remote control via heartbeat responses, and IPv6 are future work.
