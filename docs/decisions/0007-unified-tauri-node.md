# ADR 0007: Unified Tauri Node

- Status: Accepted
- Date: 2026-12-24

## Context

The previous design split the server and client application. Maintaining two products duplicated responsibilities for storage, API serving, UI hosting, and network identity. Device control is moving to a decentralized model where every application instance can store data and talk to devices directly.

## Decision

Use one Tauri application called a Node. A Node always runs its backend. In desktop mode it displays the SPA in the Tauri window; with `--server` it hides the window and serves the SPA over HTTP on port `4545` (`/` static files, `/api/...` API, `/health`). A Node stores its own data in SQLite by default or PostgreSQL when `DATABASE_URL` is set. Devices own their state in NVS and send hello/telemetry to a primary Node.

## Consequences

- There is no separate central server and no separate client application to maintain.
- Desktop and server modes share the same backend and frontend; server mode does not show UI.
- Synchronization between Nodes and group-key encryption are queued features.
- The existing `api/` and `web/` directories remain separate until the Tauri merge is done.
