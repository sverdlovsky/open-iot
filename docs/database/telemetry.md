# Telemetry

## `Telemetry`

| Column | Type | Constraints | Meaning |
| --- | --- | --- | --- |
| `cat` | `TIMESTAMPTZ` | not null, default `now()` | Time the server stored the packet. |
| `device` | `INT` | not null, FK `Devices(id) ON DELETE CASCADE` | Source device. |
| `payload` | `JSONB` | not null | Measurement dictionary. |

There is no surrogate primary key. Multiple rows may be identical. Index `telemetry_device_cat_idx` on `(device, cat DESC)` supports per-device chronological reads planned for charts.

## Semantics

- Each accepted telemetry packet is inserted as one row with server-generated time through the `device_telemetry` PostgreSQL function. Device clocks are not used for the timestamp; `cat` uses its `now()` default.
- `payload` is a dictionary of measurements. Example content for a thermometer includes temperature and humidity in the same packet. Exact keys are kind-specific and not validated by the server in Stage 1.
- Telemetry means measurements, not control parameters. Device state is never stored here.
- A telemetry-bearing heartbeat both updates presence and inserts a row. A telemetry-less heartbeat inserts nothing.
- Arbitrary incoming fields are accepted; the server does not reject unknown fields in Stage 1.
- Payloads larger than `MAX_TELEMETRY_BYTES` are rejected. Packets arriving sooner than `TELEMETRY_MIN_INTERVAL_SECONDS` after the previous accepted telemetry packet are rejected. Rejection does not undo presence update for the heartbeat. The last accepted telemetry timestamp used for rate limiting is kept with presence in memory or Redis, not in PostgreSQL.
- Centralized devices do not buffer or retry failed telemetry. Lost packets are not recovered.

## Storage shape

- The table is a plain PostgreSQL table. It is not partitioned; the old commented partition example is removed from the schema.
- No retention policy is implemented. All accepted rows remain until manually deleted or the device is deleted.
- Validation and chart-oriented parsing are deferred to a later stage. Parsing will depend on the device kind and chart.
- In a future decentralized mode no server telemetry is collected; devices will retain 24 hours locally instead.

## API mapping

Telemetry is submitted through the optional `telemetry` field of `POST /v1/dev/telemetry`, which also acts as the heartbeat endpoint described in [device-to-server.md](../api/device-to-server.md).
