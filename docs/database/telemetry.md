# Telemetry

## `Telemetry`

| Column | Type | Constraints | Meaning |
| --- | --- | --- | --- |
| `cat` | `BIGINT` / `INTEGER` | primary key, not null | Device timestamp in Unix microseconds. |
| `device` | `INT` | not null, FK `Devices(id) ON DELETE CASCADE` | Source device. |
| `payload` | JSON object | not null | Measurement dictionary sent by the device. |

Primary key: `cat`. Index `telemetry_device_cat_idx` on `(device, cat DESC)` supports per-device chronological reads and finding the latest telemetry.

A packet is identified by the device-provided timestamp. There is no separate packet id, part index, or payload flattening.

## Packet shape

Device submissions use this packet shape:

```json
{
  "payload": {"t": 18.4},
  "cat": 1766481600000000
}
```

- `payload` is a dictionary stored as one telemetry row.
- `cat` is a Unix timestamp in microseconds produced by the device. Device time is synchronized on every `hello`.
- Duplicate `cat` values are ignored by `ON CONFLICT` / `INSERT OR IGNORE`.

## Semantics

- There is no server or Node receive timestamp (`received_at`). Device time is authoritative for `cat`.
- The Node does not validate payload contents by device kind in MVP. Arbitrary keys and nested structures inside the dictionary are stored as is.
- Telemetry is measurements, not control parameters.
- A device queues telemetry packets in RAM when the Node is unreachable, as specified in [device-to-node.md](../api/device-to-node.md). The queue is sent as a whole; a `200` response clears it.
- The latest telemetry time for status display is read from stored telemetry timestamps as `MAX(cat)`; there is no separate presence record.
- Objects are stored as JSONB in PostgreSQL and JSON text in SQLite. Engine differences are summarized in [README.md](README.md).

## Storage shape

- The table is a plain table and is not partitioned.
- No retention policy is implemented. Rows remain until manually deleted or the device is deleted.
- Validation and chart-oriented parsing are deferred to the roadmap. Future chart parsing depends on the device kind.
- Future synchronization can deduplicate telemetry by the `cat` primary key.

## API mapping

Telemetry is submitted through the device-to-Node protocol described in [device-to-node.md](../api/device-to-node.md). Latest outdoor and indoor temperatures are read from telemetry by `kind` and payload key `t`.
