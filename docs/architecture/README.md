# Architecture overview

open-iot is decentralized around **Nodes**. A Node is one instance of the unified Tauri application: it always runs the backend, and either shows the SPA in a desktop window or runs headless with `--server` and serves the SPA over HTTP on port `4545`. There is no separate central server or separate client application.

Devices are ESP32-C3 nodes that talk to their primary Node on port `45454`, store their own configuration in NVS, and expose health and control endpoints on ports `80` and `54545`. The web interface reads device metadata and telemetry from the Node database, while reachability is checked by calling each device's `/health` endpoint directly.

```mermaid
flowchart LR
    User([User])
    Web[Web client SPA]
    Proxy[Optional reverse proxy]
    Node[Node Tauri app]
    DB[(SQLite or PostgreSQL)]
    Device[ESP32 device]
    Other[Other Nodes - future]

    User --> Web
    Web -->|HTTP /api on :4545| Proxy
    Proxy -->|forwards :4545| Node
    Node -->|serves frontend on :4545| Web
    Node <-->|device metadata and telemetry| DB
    Device -->|hello and telemetry :45454| Node
    Node -.->|future device requests :54545| Device
    Web -->|health check :80| Device
    Node -.->|sync and discovery :45454| Other
    Web -.->|broadcast discovery :54545| Device
```

## Components

- **Node** is the Tauri application. Its backend is always active. In normal mode it displays the SPA in the Tauri window. In server mode (`--server`) it hides the UI and serves the SPA on `4545` at `/`, exposes Node API under `/api/`, and returns `200` on `/health`.
- **Web client SPA** is the same frontend in both modes. It reads devices and telemetry from the Node database and calls device `/health` directly on port `80` to determine reachability.
- **Database** is SQLite by default and PostgreSQL when `DATABASE_URL` is set. Each Node stores its own local data.
- **Device** is an ESP32-C3 device running ESP-IDF firmware. It sends `hello` on boot, periodically samples measurements into an in-memory telemetry queue, and sends the queue to its primary Node. Configuration parameters live in NVS.
- **Optional reverse proxy** can terminate HTTPS for the Node HTTP port `4545` if the deployment needs it. The Node itself serves plain HTTP in MVP.

## Important boundaries

- There is no authentication, account system, server password, device token, or traffic encryption in MVP. Port `4545` is trusted at the network level or protected by an external reverse proxy.
- A device belongs to one primary Node. The compiled primary Node address is used only when NVS has no value; NVS wins afterwards.
- Synchronization between Nodes is a queued feature. Synchronized Nodes will form a group where every Node sees all devices of the other Nodes. There are no per-user accounts.
- Group key encryption is the next queued feature after basic device-Node communication. It applies to ports `45454` and `54545` and is not part of port `4545` or device `/health` on port `80`.
- Remote management of NATed devices through telemetry responses remains planned. See [roadmap.md](roadmap.md).

## Detailed documents

- [system.md](system.md): actors, MVP scope, ports, and data flows
- [state-and-status.md](state-and-status.md): state, telemetry timing, health checks, and status colors
- [security.md](security.md): trust boundaries, MVP exposure, and queued encryption
- [configuration.md](configuration.md): Node, firmware, and port settings
- [roadmap.md](roadmap.md): queued features and ideas
