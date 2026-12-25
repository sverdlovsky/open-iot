# Node HTTP surface

A Node runs its backend in both desktop and server modes. In server mode (`--server`) it hides the UI window and serves the SPA over HTTP on port `4545`.

## Routes

| Method and path | Behavior |
| --- | --- |
| `GET /` | Serve the SPA static frontend. |
| `/api/...` | Node API used by the SPA and any other local clients. |
| `GET /health` | Return `200` when the Node is running. Used to check if a Node is alive. |

The exact `/api/...` subpaths are not fixed as a full catalog yet. The current implementation exposes `GET /api/devices`, which returns known devices with metadata and `last_seen` (latest `Telemetry.cat`), plus `indoor_temperature` and `outdoor_temperature` values from the latest telemetry where `payload.t` exists. Future routes will cover reading stored telemetry history, settings, and synchronization operations.

## Request flow

1. The SPA calls the Node API on the same Node to load devices and latest temperatures. Device metadata and telemetry displayed by the web client come from the database through `/api/...`.
2. For each device the SPA calls the device `/health` endpoint on port `80` directly. This direct check is the only device-originated liveness data the web client gets outside the database.
3. The SPA uses a refresh timer with default `REFRESH_INTERVAL_SECONDS=60`. The timer runs in the web page, so no background Node polling occurs when no page is open.
4. Device metadata changes are applied when the device sends `hello`. There is no state mirror column in the database and no full state-update endpoint in the current implementation.

## Desktop mode

In normal desktop mode the Tauri application shows the same SPA in its window and the backend is always active. The backend starts a local HTTP API on `127.0.0.1:4545`, and the desktop webview calls `/api/devices` there. Server mode (`--server`) that serves the SPA on the public port is planned but not implemented yet.

## Authentication and transport

- No authentication, accounts, or tokens exist in MVP. Any client that can reach `4545` can access the UI and API.
- The Node serves plain HTTP. If HTTPS or access restriction is needed, place `4545` behind nginx or another reverse proxy.
- The Node `/health` endpoint returns `200`; the response body is not part of the contract.
- Port `45454` is not part of this HTTP surface. It is used only for Node/device network messages.
