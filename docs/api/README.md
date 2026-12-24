# API and network interfaces

open-iot has no single server API anymore. A Node exposes an HTTP web surface, and Nodes and devices exchange network messages on dedicated ports. The device-to-Node `hello` and `telemetry` transport is defined; Node synchronization, broadcast discovery, and direct device API requests are still being designed. This directory documents the agreed surfaces and message contracts without inventing final endpoint names for unfinished surfaces.

## Surfaces and ports

| Surface | Caller | Port | Protocol | Document |
| --- | --- | --- | --- | --- |
| Node HTTP | Web client / browser | `4545` | HTTP | [node-http.md](node-http.md) |
| Node network | Devices and other Nodes | `45454` | HTTP/1.1 over TCP | [device-to-node.md](device-to-node.md) |
| Device API | Web client / Node | `54545` | TCP by default | [client-to-device.md](client-to-device.md) |
| Device health | Web client / Node | `80` | HTTP | [client-to-device.md](client-to-device.md) |
| Node health | Health checker | `4545` | HTTP | [node-http.md](node-http.md) |

## Authentication and encryption

- MVP has no authentication, accounts, passwords, tokens, or TLS certificates.
- Node HTTP on `4545` is plain HTTP. An operator may place it behind an external HTTPS reverse proxy.
- Ports `45454` and `54545` are plaintext in MVP. The next queued feature adds symmetric group-key encryption for all requests on these two ports, including synchronization, updates, and broadcast requests.
- Device `/health` on port `80` stays outside group-key encryption.
- There is no `X-User-Email`, JWT, `DEVICE_API_TOKEN`, public key, or self-signed device certificate.

## Conventions

- Data exchange uses JSON unless an endpoint is only a health check.
- Device telemetry timestamps use Unix seconds (`cat`) supplied by the device. Device measurement ids are strings generated with the Node-provided offset.
- Field names use `snake_case`.
- The word `payload` is used for the outer telemetry packet field and for `Telemetry.payload`; measurement dictionaries are called telemetry.
- Device state is owned by the device in NVS and mirrored in the Node database. The web client reads state from the Node API, not directly from the device.
- The only data the web client gets directly from a device is the `/health` response; everything else comes from the Node database.

## Surface catalog

### Node HTTP surface (`4545`)

| Path | Purpose | Status |
| --- | --- | --- |
| `/` | Serve the SPA static frontend in server mode | Agreed |
| `/api/...` | Node API for device metadata, state, telemetry, and app operations | Surface agreed; concrete paths TBD |
| `/health` | Return `200` when the Node is alive | Agreed |

### Node network surface (`45454`)

| Message | Purpose | Status |
| --- | --- | --- |
| `POST /hello` | Device boot registration and parameter synchronization | Agreed |
| `POST /telemetry` | Device sends queued telemetry packets, optional future response with control parameters | Agreed |
| Node sync/discovery | Future synchronization, Node list sharing, broadcasts | Queued |

### Device surface (`54545` and `80`)

| Surface | Purpose | Status |
| --- | --- | --- |
| `GET /health` on port `80` | Return `200` when the device is alive and directly reachable | Agreed |
| Direct API on port `54545` | State reads/updates and future broadcast discovery | Port and role agreed; concrete requests TBD |

## Versioning

The previous `/v1` path prefix belonged to the old central server API. With no fixed endpoint catalog yet, path names and versioning will be decided together with the concrete Node API and device message contracts. Do not assume the old `/api/dev` or `api.${DOMAIN}` hosts exist.

## Related documents

- [node-http.md](node-http.md)
- [device-to-node.md](device-to-node.md)
- [client-to-device.md](client-to-device.md)
