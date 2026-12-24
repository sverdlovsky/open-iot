# ADR 0010: Device timestamps, measurement ids, and payload flattening

- Status: Accepted
- Date: 2026-12-24

## Context

Devices can be offline from their Node and queue telemetry in RAM. The Node cannot use arrival time as the measurement time, and retries or re-flashing can duplicate measurements. One device packet can carry a dictionary or nested lists of dictionaries, and every first dictionary must become a separate telemetry record.

## Decision

- The device sends packets shaped as `{"id": string, "payload": list | dict, "cat": unix_seconds}`.
- `cat` is set by the device in Unix seconds; the device clock synchronizes on every `hello`.
- The Node provides a telemetry id offset in the hello response; the device uses it to generate packet ids that stay unique across reboot and re-flashing.
- The Node recursively traverses list values until each first dictionary is found and stores each dictionary as one telemetry record without descending into it. An empty dictionary is a valid record. Primitives and non-dictionary leaves are not records.
- Telemetry stores no `received_at`; duplicates are prevented by the device id and packet id. Each flattened record carries a zero-based `part` index, so the primary key is `(device, id, part)`.
- The device queue is an in-memory list bounded by `TELEMETRY_QUEUE_MAX_ITEMS`. Each measurement appends one packet; if full the oldest item is removed. The whole queue is sent and cleared on `200`; otherwise it is retried after the next measurement. Device state and primary Node live in NVS, not the queue.

## Consequences

- Measurement data reflects the device clock at sampling time.
- Retries are idempotent by packet id and part.
- A reboot loses queued telemetry and time since the last hello may drift until the next hello.
- Duplicate prevention between Nodes works on the telemetry primary key.
