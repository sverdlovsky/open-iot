# Architecture overview

open-iot uses a centralized server for identity, device metadata, presence, and telemetry, while direct client-to-device control bypasses the server. Stage 1 implements this centralized mode only. The server runs continuously on a home server, serves the frontend and client API, and accepts outbound device registration, heartbeats, and telemetry. It never initiates connections to devices.

```mermaid
flowchart LR
    User([User])
    Client[Client SPA]
    Auth[External auth service]
    Server[open-iot server]
    DB[(PostgreSQL)]
    Presence[(Memory or Redis)]
    Device[ESP32 device]

    User --> Client
    Client -->|client API request| Auth
    Auth -->|validated request with X-User-Email| Server
    Server -->|frontend and device metadata| Client

    Server -->|users, devices, telemetry| DB
    Server -->|last seen timestamp| Presence

    Device -->|registration, heartbeat, optional telemetry| Server
    Client -->|direct HTTPS snapshot and state updates| Device
```

## Components

- **Client SPA** serves the single-page interface. It loads device metadata from the server, probes devices directly, and derives status colors from presence and direct reachability.
- **External auth service** authenticates users and injects `X-User-Email` before requests reach the client API.
- **Server** is a Rust/Axum application. It serves static frontend assets, exposes the client API at `api.${DOMAIN}` and the device API at `dev.api.${DOMAIN}` or `/api/dev`, stores durable data in PostgreSQL, and keeps presence in memory or Redis.
- **PostgreSQL** stores users, ownership links, devices, telemetry, and the inactive scenario table.
- **Memory or Redis** stores ephemeral presence. In-memory presence is lost on server restart; Redis is optional and recommended only when running multiple server instances.
- **ESP32 device** registers on boot, sends periodic heartbeats with optional telemetry, and runs a small HTTPS server for direct client requests. Device state and private keys stay on the device.

## Important boundaries

- The server does not know device state, expose current telemetry to clients, or determine direct client-to-device reachability.
- Direct control works only when the client has network access to the device. Devices behind NAT remain visible to the server through outbound heartbeats but may show the blue unreachable status.
- Remote control through heartbeat responses and decentralized mode are deferred. See [roadmap.md](roadmap.md).

## Detailed documents

- [system.md](system.md): actors, Stage 1 scope, and data flow
- [state-and-presence.md](state-and-presence.md): heartbeats, presence, and status colors
- [security.md](security.md): trust boundaries, authentication, and known risks
- [configuration.md](configuration.md): server and device settings
- [roadmap.md](roadmap.md): deferred features and ideas
