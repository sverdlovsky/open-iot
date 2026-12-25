# ADR 0010: Device timestamps and payload records

- Status: Accepted
- Date: 2026-12-24

## Context

Devices can be offline from their Node and queue telemetry in RAM. The Node cannot use arrival time as the measurement time, and retries or re-flashing can duplicate measurements. Earlier designs used packet ids, offsets, and payload flattening, which added complexity to the device and database.

## Decision

- The device sends packets shaped as `{"payload": dict, "cat": unix_microseconds}`.
- `cat` is set by the device in Unix microseconds; the device clock synchronizes on every `hello`.
- There is no telemetry id offset, packet id, or payload flattening. Each payload dictionary is stored as one telemetry row keyed by `cat`.
- Telemetry stores no `received_at`; duplicate timestamps are ignored by the `cat` primary key.
- The device queue is an in-memory list bounded by `TELEMETRY_QUEUE_MAX_ITEMS`. Each measurement appends one packet; if full the oldest item is removed. The whole queue is sent and cleared on `200`; otherwise it is retried after the next measurement.

## Consequences

- Measurement data reflects the device clock at sampling time.
- Retries are idempotent by the device timestamp.
- A reboot loses queued telemetry and time since the last hello may drift until the next hello.
- Packet identification relies on sufficiently unique device timestamps.
