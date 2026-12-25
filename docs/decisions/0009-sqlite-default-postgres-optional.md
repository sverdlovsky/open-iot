# ADR 0009: SQLite by default, PostgreSQL when configured

- Status: Accepted
- Date: 2026-12-24

## Context

Each Node is a self-contained Tauri application and should work without an external database service. Some deployments can still provide PostgreSQL through `DATABASE_URL`. The previous API delegated multi-step SQL workflows to PostgreSQL functions.

## Decision

Use local SQLite when `DATABASE_URL` is unset and PostgreSQL when it is set. Expose the same storage operations and domain types from Rust for both engines where possible. Keep PostgreSQL-specific schema in `.config/postgres/init.sql`; SQLite uses `.config/sqlite/init.sql`. Each engine uses its own queries; PostgreSQL keeps write and aggregation workflows in SQL functions. Users and per-user access are removed. Add Nodes (text id), Devices (node reference, metadata, no vendor/pub_key), and Telemetry with device, device timestamp, and payload.

## Consequences

- A Node works out of the box with a local file database.
- Each engine keeps its own schema and queries; engine-specific JSON and timestamp handling belongs in the storage layer.
- `DATABASE_URL` is optional rather than required.
- `REDIS_URL` and presence storage are no longer needed for status; last telemetry time comes from the database.
