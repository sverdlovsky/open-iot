# State and presence

## Definitions

- **Heartbeat** is the device's periodic request to the server. It proves liveness and may carry telemetry.
- **Presence** is the server-side record of the last time a heartbeat or registration was received.
- **Telemetry** is a dictionary of measurements sampled by the device.
- **State** is a dictionary of control parameters stored on the device.
- **Snapshot** is a direct device response containing both `state` and `telemetry`.

State and telemetry are different concepts. The server stores telemetry history but never stores device state.

## Device schedule

Devices are provisioned with two timing settings:

| Setting | Default | Meaning |
| --- | --- | --- |
| `HEARTBEAT_INTERVAL_SECONDS` | `60` | Delay between heartbeat requests |
| `TELEMETRY_EVERY_N_HEARTBEATS` | `5` | Every Nth heartbeat also carries telemetry |

Example with defaults: one request per minute; every fifth request carries telemetry and therefore includes both liveness and measurements.

- A heartbeat without telemetry is a `POST /v1/dev/telemetry` request containing only `id`, and receives `200` with an empty response body.
- A heartbeat with telemetry includes a `telemetry` dictionary in the same request body. The server records presence and inserts one telemetry row.
- Registration also counts as device activity for presence.
- The device keeps the same schedule when the server is unavailable. Centralized mode has no local buffering: failed telemetry is discarded and not retried.
- Timing settings are provisioned into firmware. Changing them remotely through a heartbeat response is a future feature.

## Presence storage

Last-seen timestamps are not stored in PostgreSQL. The server uses:

- an in-process store when `REDIS_URL` is not set;
- Redis when `REDIS_URL` is set.

Consequences:

- With in-memory storage, restarting the server loses all presence data and every device appears offline (red) until its next heartbeat or registration.
- With Redis, presence survives an application restart while the stored entry remains valid.
- Running multiple server instances is not required. If an administrator runs more than one instance, Redis is recommended so all instances share presence.
- There is no database migration or command queue tied to presence.

## Online determination

The server considers a device online when its last-seen time is within `DEVICE_OFFLINE_TIMEOUT_SECONDS` (default `900`, or 15 minutes). The client list response exposes both `last_seen` and a server-computed `online` boolean so the client does not need to know the threshold.

`last_seen` is shown in the UI as a small gray text under the device, allowing the user to estimate how long until the next heartbeat and possible server response.

## Frontend status colors

Status colors are a frontend abstraction built from two inputs: the server's presence metadata and the result of the client's direct request to the device. The server knows only presence (`online`/`last_seen`); it does not know colored status.

Evaluate in this order:

| Condition | Status | Color | Meaning |
| --- | --- | --- | --- |
| `online` is false, or there is no last-seen time | Offline | Red | The server has not received a recent heartbeat. The device is probably powered off or disconnected. |
| `online` is true and the direct request to the device fails | Unreachable | Blue | The server recently heard from the device, but the client cannot reach it, for example because of NAT. |
| `online` is true, direct request succeeds, and `state` reports off | Reachable, off | Gray | The device is reachable and reports its off state. |
| `online` is true, direct request succeeds, and `state` reports on | Reachable, on | Green | The device is reachable and reports its on state. |

Notes:

- Because Stage 1 has only direct control, blue means direct management is unavailable. The original design intent for blue included queuing a change for the next heartbeat response; that remote path is not implemented yet and belongs to the roadmap.
- Kinds without a meaningful power state use the same reachability/availability model where applicable; kind-specific presentation is defined per kind.
- The client should not treat a failed heartbeat as proof that direct access is impossible, but red takes precedence and suppresses direct probing in the UI flow.

## Direct state and telemetry

- When the client opens the page, it fetches device metadata from the server and requests a snapshot directly from each reachable device.
- A snapshot returns the full `state` dictionary and the current `telemetry` dictionary. Measurements are taken at request time and returned immediately.
- State parameters are requested together with telemetry on the first direct request. There is no separate state cache on the server or in the browser contract.
- State changes are sent directly with a partial state update. The device stores the new values only in its own memory/storage.
- If two clients update the same device concurrently, both requests receive `200`; the last write wins.
- The server learns nothing about direct state changes. With manual refresh in Stage 1, other clients see changes on the next page refresh. Automatic refresh roughly once a minute is deferred to the roadmap.
- Centralized telemetry is sampled by the device and sent immediately on telemetry-bearing heartbeats. The device does not accumulate measurements between sends. Decentralized mode will use local 24-hour accumulation instead.

## Presence and state invariants

- Registration upserts the device and updates presence.
- A successful `POST /v1/dev/telemetry` request updates `last_seen` even when an attached telemetry payload is rejected for size or rate limits.
- No server endpoint waits for or initiates contact with a device.
- Device state never affects server presence.
- Restarting the server without Redis marks all devices offline until the next heartbeat, even though stored device metadata and telemetry remain available.
