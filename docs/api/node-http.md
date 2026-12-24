# Node HTTP surface

A Node runs its backend in both desktop and server modes. In server mode (`--server`) it hides the UI window and serves the SPA over HTTP on port `4545`.

## Routes

| Method and path | Behavior |
| --- | --- |
| `GET /` | Serve the SPA static frontend. |
| `/api/...` | Node API used by the SPA and any other local clients. |
| `GET /health` | Return `200` when the Node is running. Used to check if a Node is alive. |

The exact `/api/...` subpaths are not fixed yet. They will cover the operations needed by the frontend:

- listing devices known to this Node with their metadata and current database state mirror;
- reading stored telemetry for a device and the latest telemetry timestamp;
- updating device state through the UI (the Node updates its database representation and attempts device delivery);
- future settings and synchronization operations.

## Request flow

1. The SPA calls the Node API on the same Node to load devices and stored data. All device state displayed by the web client comes from the database through `/api/...`.
2. For each device the SPA calls the device `/health` endpoint on port `80` directly. This direct check is the only device-originated liveness data the web client gets outside the database.
3. The SPA uses a refresh timer with default `REFRESH_INTERVAL_SECONDS=60`. The timer runs in the web page, so no background Node polling occurs when no page is open.
4. A state change initiated by a UI element goes through the Node API. The Node updates its state mirror in the database and attempts to deliver the change to the device on port `54545` when reachable. The physical device state remains authoritative and can be reconciled on `hello`.

## Desktop mode

In normal desktop mode the Tauri application shows the same SPA in its window and the backend is still active. How the desktop webview reaches the Node API (internal Tauri transport or local HTTP) will be finalized when `api/` and `web/` are merged into the Tauri application. The HTTP surface on `4545` is the canonical server-mode interface.

## Authentication and transport

- No authentication, accounts, or tokens exist in MVP. Any client that can reach `4545` can access the UI and API.
- The Node serves plain HTTP. If HTTPS or access restriction is needed, place `4545` behind nginx or another reverse proxy.
- The Node `/health` endpoint returns `200`; the response body is not part of the contract.
- Port `45454` is not part of this HTTP surface. It is used only for Node/device network messages.
