# ADR 0009: SQLite by default, PostgreSQL when configured

- Status: Accepted
- Date: 2026-12-24

## Context

Each Node is a self-contained Tauri application and should work without an external database service. Some deployments can still provide PostgreSQL through `DATABASE_URL`. The previous API delegated multi-step SQL workflows to PostgreSQL functions.

## Decision

Use local SQLite when `DATABASE_URL` is unset and PostgreSQL when it is set. Expose the same storage operations and domain types from Rust for both engines where possible. Keep PostgreSQL-specific schema in `.config/postgres/init.sql`; SQLite uses equivalent tables and types. Remove PostgreSQL-specific API functions from the shared contract. Users and per-user access are removed. Add Nodes (text id), Devices (node reference, state mirror, no vendor/pub_key), and Telemetry with device, packet id, flattened part, device timestamp, and payload.

## Consequences

- A Node works out of the box with a local file database.
- The schema and queries must stay conceptually portable; engine-specific JSON and timestamp handling belongs in the storage layer.
- `DATABASE_URL` is optional rather than required.
- `REDIS_URL` and presence storage are no longer needed for status; last telemetry time comes from the database.
