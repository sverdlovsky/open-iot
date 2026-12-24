# System architecture

## Purpose

open-iot is decentralized: every **Node** is a Tauri application that contains the backend, local storage, and the web interface. The same application can show the SPA in a desktop window or run headless as a server. Devices operate independently, send telemetry to their primary Node, and expose direct health and control endpoints.

There is no central server, separate client product, account system, or central/decentralized split.

## Terminology

- **Node**: one instance of the Tauri application. It is both the application and the server; the old client/server split no longer exists.
- **Web client**: the SvelteKit SPA rendered inside the Tauri window or served by a Node in server mode.
- **Device**: an ESP32-C3 firmware node such as `thermometer_indoor` or `thermometer_outdoor`.
- **Primary Node**: the Node a device normally contacts for `hello` and telemetry.
- **Hello**: the first request a device sends to its primary Node on boot. It registers/updates the device and synchronizes Node-assigned parameters.
- **Telemetry**: one measurement dictionary stored by the Node. A device submission can flatten into several telemetry records.
- **State**: device control parameters stored on the device in NVS and mirrored in the Node database.
- **Health**: a plain `GET /health` returning `200`, used to check whether a Node or device is alive.

## MVP scope and completion criterion

The MVP is complete when an outdoor thermometer built on ESP32-C3 with a DS18B20 sends temperature to a Node, the Node stores it in SQLite, and the web interface weather widget displays that temperature from the database.

The indoor thermometer based on ESP32-C3 with a SHT40 is documented as a separate kind and uses the same pipeline, but it is not required to declare the MVP complete. Synchronization, encryption, scenarios, broadcasts, and firmware update are queued features described in [roadmap.md](roadmap.md).

## Node modes

- **Desktop mode**: the Tauri application starts with its window and renders the SPA in the Tauri webview. The backend is always active.
- **Server mode**: started with `--server`. No window or UI is created. The backend serves the SPA over HTTP on port `4545`: `/` serves static files, `/api/...` exposes Node APIs, and `/health` returns `200`.

The backend is the same in both modes. How the desktop webview reaches the backend API is finalized when `api/` and `web/` are merged into the Tauri application; the HTTP surface on `4545` remains the documented server-mode surface.

## Ports

| Port | Owner | Purpose |
| --- | --- | --- |
| `4545` | Node | HTTP web surface in server mode: static SPA at `/`, Node API under `/api/...`, `GET /health`. Not encrypted by the Node; optional reverse proxy may terminate TLS. |
| `45454` | Node | Unicast and broadcast network traffic for Nodes and devices: device `hello` and telemetry, future Node-to-Node sync/discovery, future device broadcasts looking for nearby clients. Future encryption uses the group key. |
| `54545` | Device | Direct device traffic from web clients/Nodes, including state changes and future broadcast discovery of active devices. Future encryption uses the group key. |
| `80` | Device | Plain `GET /health` returning `200`, used for liveness checks when the app loads or refreshes data. Excluded from future group-key encryption. |

`USE_UDP=false` by default, so transport uses TCP. UDP behavior is not implemented yet.

## Device provisioning and hello

Before flashing, the firmware contains a compiled default primary Node address. On boot:

1. If NVS has no primary Node value, the firmware copies the compiled value into NVS.
2. If NVS already has a value, the compiled value is ignored so the device can be reassigned to another Node later.
3. Clearing NVS is done with a separate simple firmware, after which the main firmware can be flashed again.
4. The device sends `hello` to its primary Node on port `45454`.

`hello` contains the initial device values: id, IP, name, kind, room, and state information needed to update the database mirror. It registers or updates the device by id. The response supplies Node-assigned parameters:

- current time, used to synchronize the device clock on every hello;
- current encryption key, once encryption exists;
- telemetry id offset, chosen by the Node for this device id so device-generated measurement ids do not collide after reboot or re-flashing;
- in the future, the list of known Nodes so the device can switch if its primary Node is unavailable, and pending control parameters.

The Node stores its known Nodes in the `Nodes` table. Synchronized Nodes will share their device lists with each other in a future feature. Adding or removing a Node from the list will rotate the encryption key when encryption is implemented.

## Telemetry flow

A device measures on its timer and builds one packet per measurement:

```json
{
  "id": "12",
  "payload": {"temperature": 22.4},
  "cat": 1766481600
}
```

- `id` is a string generated by the device using the Node-provided offset.
- `payload` is a dictionary or nested lists of dictionaries.
- `cat` is the device Unix timestamp in seconds.
- The device appends each new packet to an in-memory queue. Parameters such as state live in NVS; the telemetry queue does not.
- The whole queue is sent to the Node. If the Node returns `200`, the queue is cleared. Otherwise the queue remains and is sent again after the next measurement.
- The device continues measuring on schedule while the Node is unavailable.
- The maximum queue length is configured by `TELEMETRY_QUEUE_MAX_ITEMS`. When full, the oldest one item is removed on each measurement before appending the new one.
- A Node flattens each packet payload: if the payload is a dictionary it is one record; lists are traversed recursively until the first dictionary is found, and each dictionary is stored as a separate telemetry row without descending into it. Empty dictionaries are valid records.

The Node stores flattened dictionaries in SQLite by default or PostgreSQL when `DATABASE_URL` is set. There is no received timestamp and no duplicate recovery beyond the device-provided measurement id. Telemetry primary key includes device, packet id, and flattened part.

## Web, state, and health

- The web client reads devices, state, and telemetry history from the Node database through the Node API. Device state is always displayed from the database representation.
- The actual state is owned by the device and stored in its NVS. The database representation is independent of the physical device state.
- The database state copy is updated when a web state-update request is processed or when `hello` reports the device state.
- State changes happen from UI elements through the API. The device receives the update when direct communication on port `54545` is possible; the device can later report its actual state on `hello`.
- The web client calls each device `/health` on port `80` whenever it refreshes data. It requests Node database data at the same time. The refresh timer is owned by the web page, default `REFRESH_INTERVAL_SECONDS=60`, so a Node does not poll devices in the background when nobody has the page open.
- There is no presence subsystem. Last telemetry time is read from stored telemetry timestamps.

See [state-and-status.md](state-and-status.md) for status colors and refresh behavior.

## Independent operation and future synchronization

Devices and Nodes act independently. A device keeps sampling and queueing while the Node is unreachable, and a Node works against its local database without any other Node.

Future synchronization will duplicate data between applications. Synchronization groups replace accounts: synchronized Nodes receive access to all devices of each other, with no per-user roles. Nodes share their device lists and known Nodes; devices can learn other Nodes from `hello` responses and be reassigned. Duplicate telemetry is avoided by the telemetry primary key. Details are in [roadmap.md](roadmap.md).

## Persistence

| Data | Storage | Notes |
| --- | --- | --- |
| Nodes | SQLite or PostgreSQL | Known Nodes and local Node identity |
| Devices and state mirror | SQLite or PostgreSQL | State is a mirror, actual state is on device NVS |
| Telemetry | SQLite or PostgreSQL | Device timestamp and flattened dictionaries |
| Scenarios | SQLite or PostgreSQL | Placeholder only |
| Device state | Device NVS | Persists across reboot |
| Telemetry retry queue | Device RAM | Cleared on `200`, lost on reboot |
| Device primary Node | Device NVS | Compiled fallback used only when empty |

## Related documents

- [state-and-status.md](state-and-status.md)
- [security.md](security.md)
- [configuration.md](configuration.md)
- [roadmap.md](roadmap.md)
- [API overview](../api/README.md)
- [Database overview](../database/README.md)
