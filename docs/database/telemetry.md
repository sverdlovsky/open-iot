# Telemetry

## `Telemetry`

| Column | Type | Constraints | Meaning |
| --- | --- | --- | --- |
| `id` | `TEXT` | not null, part of primary key | Device-generated measurement id. |
| `part` | `INT` | not null, part of primary key | Zero-based index of the flattened dictionary inside one packet payload. |
| `device` | `INT` | not null, FK `Devices(id) ON DELETE CASCADE` | Source device. |
| `cat` | `BIGINT` | not null | Device timestamp in Unix seconds. |
| `payload` | JSON object | not null | One flattened measurement dictionary. |

Primary key: `(device, id, part)`. Index `telemetry_device_cat_idx` on `(device, cat DESC)` supports per-device chronological reads and finding the latest telemetry.

`part` is required because one device packet can contain a list that flattens into several separate dictionaries. The packet itself is identified by `(device, id)`; each stored record is identified by `(device, id, part)`.

## Packet and flattening

Device submissions use this packet shape:

```json
{
  "id": "12",
  "payload": [{}, {}, {}],
  "cat": 1766481600
}
```

- `id` is a device-generated string measurement id. The device forms it using the telemetry id offset supplied by the Node so ids remain unique across reboots and re-flashing.
- `payload` is the payload field name. It can be a single dictionary or nested lists.
- `cat` is a Unix timestamp in seconds produced by the device. Device time is synchronized on every `hello`.
- If `payload` is a dictionary, it is one record as is, even if empty.
- If `payload` is a list, the Node recursively walks lists until it finds the first dictionary. That dictionary is stored as is and traversal does not descend into it. Primitives and non-dictionary leaves are not records.
- Example: `[{}, {}, {}]` produces three `{}` records.
- Example: `[[{"a": {}, "b": []}, {}], [{}, {}]]` produces four records: `{"a": {}, "b": []}`, `{}`, `{}`, `{}`.

Each flattened dictionary becomes one row with the same packet `id`, `device`, and `cat`, and an incrementing `part`.

## Semantics

- There is no server or Node receive timestamp (`received_at`). Device time is authoritative for `cat`, and duplicate prevention uses the device measurement id instead.
- Duplicate `(device, id)` packets are prevented by the primary key. A retried packet does not create a second copy.
- The Node does not validate payload contents by device kind in MVP. Arbitrary keys and nested structures inside a dictionary are stored as is.
- Telemetry is measurements, not control parameters. Device state is never stored here.
- A device queues telemetry packets in RAM when the Node is unreachable, as specified in [device-to-node.md](../api/device-to-node.md). The queue is sent as a whole; a `200` response clears it.
- The latest telemetry time for status display is read from stored telemetry timestamps; there is no separate presence record.
- Objects are stored as JSONB in PostgreSQL and JSON text in SQLite. Engine differences are summarized in [README.md](README.md).

## Storage shape

- The table is a plain table and is not partitioned.
- No retention policy is implemented. Rows remain until manually deleted or the device is deleted.
- Validation and chart-oriented parsing are deferred to the roadmap. Future chart parsing depends on the device kind.
- Future synchronization deduplicates telemetry by the telemetry primary key including flattened `part`.

## API mapping

Telemetry is submitted through the device-to-Node protocol described in [device-to-node.md](../api/device-to-node.md).
