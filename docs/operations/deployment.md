# Deployment

## Node application

A Node is one Tauri application instance. Its backend is always active.

- **Desktop mode**: starts with a window and renders the SPA in the Tauri webview.
- **Server mode**: starts with `--server`, shows no UI window, and serves the SPA on HTTP port `4545` (`/` static files, `/api/...` Node API, `/health` returning `200`).

There is no separate central server deployment. Multiple Nodes act independently; synchronization between them is a queued feature and will use synchronization groups instead of accounts.

The `api/` and `web/` directories remain separate until they are merged into the Tauri application. The desktop webview-to-API transport is finalized during that merge; the HTTP surface on `4545` is used in server mode.

## Ports and network requirements

| Port | Owner | Exposure |
| --- | --- | --- |
| `4545` | Node | HTTP web UI and API in server mode. Reachable by clients that open the page. |
| `45454` | Node | Device hello/telemetry and future Node-to-Node sync/discovery and broadcasts. Reachable by primary devices and future synchronized Nodes. |
| `54545` | Device | Direct device interaction and future broadcast discovery. Reachable by clients/Nodes on the same network. |
| `80` | Device | Plain `/health` endpoint used by the web client. |

- In MVP all ports are plaintext and unauthenticated. Keep `45454`, `54545`, and device port `80` on trusted local networks.
- To protect the web UI/API with HTTPS or access control, place `4545` behind nginx or another reverse proxy. The Node itself serves HTTP.
- `USE_UDP=false` by default; TCP is the only supported transport. Setting it to `true` must fail fast until UDP is implemented.
- Broadcast discovery on `45454` and `54545` is queued with synchronization.

## Database

- Default: local SQLite file managed by the Node. No external database service is required.
- `DATABASE_URL` set: PostgreSQL is used instead. The reference PostgreSQL schema is `.config/postgres/init.sql`; SQLite mirrors the logical tables and constraints.
- There is no Redis or presence service dependency. Latest telemetry time is read from the telemetry table.
- Back up the SQLite file or the PostgreSQL database to preserve Nodes, devices, metadata, and telemetry. Telemetry is not partitioned and has no automatic retention.
- No migration framework is selected yet; schema changes must update the initialization code and `.config/postgres/init.sql` when applicable.

## Device provisioning

- Firmware is expected under `firmware/<kind>/` for each device kind. ESP-IDF is the primary framework; Mbed TLS is planned for the encryption feature.
- Compile `NODE_IPV4` and/or `NODE_IPV6` into firmware as the initial Node address. On first boot, if NVS has no primary Node value, it is copied to NVS. If NVS already has a value, the compiled fallback is ignored.
- State parameters and the primary Node value live in NVS. The telemetry retry queue lives only in RAM.
- To reset NVS, flash a separate simple NVS-clear firmware, then flash the main firmware again.
- Device settings include `DEVICE_ID`, `DEVICE_NAME`, `DEVICE_KIND`, `DEVICE_ROOM`, `WIFI_SSID`, `WIFI_PASSWORD`, `USE_DHCP`, `IPV4`, `IPV4_NETMASK`, `IPV4_GATEWAY`, `IPV6`, `IPV6_GATEWAY`, `TEL_INTERVAL`, `TEL_QUEUE_MAX`, and `USE_UDP`. See [configuration.md](../architecture/configuration.md).

## Network flow

- Devices initiate `hello` and telemetry to their primary Node on port `45454`. They do not rely on the Node connecting to them.
- The web client reads data from the Node API on port `4545` and checks device `/health` on port `80`.
- Direct device changes and future device discovery use port `54545`.
- The web refresh timer defaults to 60 seconds and runs only while a page is open; there is no Node background polling loop.

## Security posture

MVP has no accounts, tokens, certificates, or traffic encryption. Port `4545` is protected only by network controls or an external proxy. Ports `45454` and `54545`, plus device port `80`, must not be exposed to untrusted networks until group-key encryption is implemented. See [security.md](../architecture/security.md).
