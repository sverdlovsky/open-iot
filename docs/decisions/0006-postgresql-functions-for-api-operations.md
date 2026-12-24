# ADR 0006: PostgreSQL functions for API operations

- Status: Superseded by ADR 0009
- Date: 2026-12-23

## Context

Device registration and telemetry insertion required several SQL statements and transaction handling in Rust. Device listing also built its response JSON in Rust even though PostgreSQL already owned the relational data. Creation timestamps are already provided by column defaults.

## Decision

Move durable write workflows and device-list response formatting into PostgreSQL functions in `init.sql`:

- `device_hello(...)` performs device upsert, user resolution/creation, and owner link creation.
- `device_telemetry(p_device, p_payload)` handles heartbeat validation and telemetry insertion; an unknown device raises SQLSTATE `23503`, which the API maps to `404 hello_required`.
- `get_devices(...)` returns the complete device-list JSONB, using presence data passed by the API.

Rust remains responsible for HTTP concerns, input validation, presence storage, and telemetry size/rate checks. No function or endpoint supplies `cat`; the column defaults `now()` are always used.

## Consequences

- The Rust API has fewer SQL statements and no registration transaction code.
- Device-list JSON is produced in one place next to the relational data.
- PostgreSQL functions become part of the schema contract and must be updated with `init.sql`.
- Presence remains outside PostgreSQL; the API passes a presence snapshot into `get_devices`.
- Telemetry submission no longer performs a separate existence query; a database error from the function tells the device to send `hello` again.
