# Client-to-device surface

Devices expose direct interfaces for web clients and Nodes:

| Port | Interface | Purpose |
| --- | --- | --- |
| `80` | `GET /health` | Plain liveness check returning `200`. |
| `54545` | Direct API | State updates and direct interaction from clients/Nodes; future broadcast discovery. |

The device owns its actual state in NVS. The Node database stores a mirror for the web interface. The web client reads state and telemetry from the Node API; the `/health` endpoint is the only device response used directly by the web client for status checks.

## Health endpoint

```http
GET http://{device.ip}/health
```

- Returns `200` when the device is alive.
- Used by the web client at page load and on each refresh timer tick, default `REFRESH_INTERVAL_SECONDS=60`.
- Not encrypted by the group key in the future encryption feature.
- Port `80` is plain HTTP and MVP has no TLS.

## Direct device port `54545`

- Receives requests from web clients/Nodes for device interaction, including state changes and future operations.
- State changes initiated in the UI go through the Node API first: the Node updates the database state mirror and attempts to send the new parameters to the device on this port when reachable.
- The physical device applies accepted changes and persists state parameters in NVS. The database mirror remains independent of the actual device state until a successful device update or `hello`.
- Exact request/response shapes and paths are not fixed yet; they will be defined separately per kind where needed.
- Port `54545` is plaintext in MVP. Group-key encryption is queued as the next feature and will cover all requests on this port, including synchronization and parameter updates.
- In the future, synchronized clients may broadcast on `54545` to find active devices. Any participant may send a broadcast; devices decide individually whether to answer.

## NAT and status

- If `/health` fails on port `80` but the device's latest telemetry timestamp is within `DEVICE_OFFLINE_TIMEOUT_SECONDS`, the frontend shows blue: the client cannot reach the device directly, likely because of NAT.
- If `/health` fails and latest telemetry is older than timeout or absent, the frontend shows red.
- If `/health` succeeds, the state mirror determines gray (off) / green (on) according to kind.
- Management through telemetry responses remains planned for NATed devices; see [roadmap.md](../architecture/roadmap.md).

## Security

- MVP has no authentication, device token, certificate, public key, or HTTPS. Anyone who can reach the device network ports can interact with it.
- Devices do not expose control over port `80`; that port only serves `/health`.
- Group-key encryption on `54545` is queued and must be implemented before exposing this port beyond trusted networks.
