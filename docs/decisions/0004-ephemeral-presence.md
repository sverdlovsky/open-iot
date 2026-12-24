# ADR 0004: Ephemeral presence

- Status: Superseded by ADR 0009 and the state/status model
- Date: 2026-12-22

## Context

The server only needs to know how recently a device sent a heartbeat. Presence changes frequently and does not need long-term history.

## Decision

Store presence in process memory by default and in Redis when `REDIS_URL` is set. Do not store last-seen time in PostgreSQL. A device is online when its last-seen time is within `DEVICE_OFFLINE_TIMEOUT_SECONDS`.

## Consequences

- Database writes are reduced and presence stays small.
- An in-memory restart makes every device red/offline until its next heartbeat. This is accepted.
- Multiple instances require Redis for consistent presence; single-process deployments do not.
