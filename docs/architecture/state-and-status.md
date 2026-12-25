# State and status

## Definitions

- **State**: device metadata stored by the Node (`ip`, `name`, `kind`, `room`); there is no separate state dictionary in the database.
- **Telemetry**: measurement dictionaries produced by a device and stored by the Node.
- **Packet**: one device submission with `payload` and `cat`.
- **Hello**: the boot request from a device to its primary Node, synchronizing identity, time, and future encryption parameters.
- **Health**: `GET /health` returning `200`; exposed on port `80` by devices and on port `4545` by Nodes.

There is no separate liveness request or presence record in the new model. Device liveness comes from the latest stored telemetry time and the direct `/health` check.

## Device timing and telemetry queue

- The device measures on its timer (`TELEMETRY_INTERVAL_SECONDS`, default `60`) and appends a packet to an in-memory queue.
- The queue length is limited by `TELEMETRY_QUEUE_MAX_ITEMS`. When full, the oldest item is removed on each measurement before appending the new one.
- The whole queue is sent to the Node. A `200` response clears the queue; any failure leaves it untouched for the next measurement attempt.
- The queue lives only in RAM. A reboot loses queued telemetry, while state and primary Node settings remain in NVS.
- The device continues measuring and trying to send while the Node is unavailable.
- Each packet `cat` is a Unix timestamp in microseconds set by the device. Device time is synchronized on every `hello`.
- A packet payload is a dictionary stored as one telemetry row keyed by `cat`. There is no packet id, offset, or payload flattening.

## State ownership

- The database keeps device metadata reported by `hello`: `ip`, `name`, `kind`, and `room`.
- There is no separate `Devices.state` column and no full state-update flow in the current implementation.
- The web interface reads device metadata and telemetry from the Node database.
- Device metadata changes are applied when the device sends `hello`.

## Refresh flow

The refresh loop belongs to the web page, not to a Node background task:

1. On page load and on the refresh timer, the web client requests device data and latest temperatures from the Node API.
2. For each device it calls `GET http://{device.ip}/health` on port `80` when status checks are implemented.
3. The web client combines database data with health results to render values and status colors.
4. The default refresh interval is `REFRESH_INTERVAL_SECONDS=60`; it is a setting.
5. When nobody has the page open, no Node-to-device health or database refresh traffic is generated from a background loop.

The weather widget obtains indoor and outdoor temperatures from stored telemetry in the database. The values are the latest telemetry row for `kind = 'thermometer_indoor'` and `kind = 'thermometer_outdoor'` where `payload.t` exists.

## Status colors

Status colors are a frontend abstraction. The Node knows its database and stored telemetry history; it does not know the colored status.

Evaluate in this order:

| Condition | Status | Color | Meaning |
| --- | --- | --- | --- |
| `/health` responds `200`, device state is off | Reachable, off | Gray | Device answers directly and reports off state. |
| `/health` responds `200`, device state is on | Reachable, on | Green | Device answers directly and reports on state. |
| `/health` fails, last telemetry is within `DEVICE_OFFLINE_TIMEOUT_SECONDS` | Unreachable | Blue | Device recently sent telemetry to its Node, but the client cannot reach it directly, for example behind NAT. |
| `/health` fails, last telemetry is older than timeout or absent | Offline | Red | Device is unavailable from the client and has not produced recent telemetry. |

Notes:

- `last_seen` is the latest stored `Telemetry.cat` for the device, read from the database. There is no separate presence service.
- The timeout default is `DEVICE_OFFLINE_TIMEOUT_SECONDS=900`.
- Kinds without a meaningful on/off state interpret the reachable state according to their kind document.
- The weather widget displays temperature from the database; status color is separate from the displayed measurement.

## Invariants

- `hello` upserts the device and updates its reported address and metadata.
- Telemetry submissions store packets with device timestamps and no receive timestamp.
- Telemetry rows are keyed by `cat`; duplicate timestamps are ignored.
- The Node never polls devices in the background; the web client initiates refresh checks.
- There is no presence subsystem in MVP.
