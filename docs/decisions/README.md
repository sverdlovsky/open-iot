# Architectural decisions

This directory records choices that are worth remembering after the code changes. A decision here is not a feature request; future ideas belong in `../architecture/roadmap.md`.

Use an ADR when:

- a choice has meaningful tradeoffs;
- several documents need the same rationale;
- a temporary workaround is accepted knowingly and should be revisited.

Keep each ADR short. State the context, the decision, the consequences, and the status. Use status `Accepted`, `Accepted (provisional)`, or `Superseded`; add a date when practical. Number files sequentially.

## Index

| ADR | Decision | Status |
| --- | --- | --- |
| `0001-factory-assigned-device-id.md` | Device id is assigned at the factory/firmware and is stable across re-flashing | Accepted (provisional) |
| `0002-shared-device-api-token.md` | All device-facing endpoints use one shared bearer token | Superseded by 0008 |
| `0003-device-certificates-and-public-keys.md` | Devices use pre-flashed key pairs and self-signed HTTPS certificates | Superseded by 0008 |
| `0004-ephemeral-presence.md` | Presence is stored in memory or Redis, not PostgreSQL | Superseded by 0009 and the state/status model |
| `0005-device-hello-telemetry-endpoints.md` | Canonical device endpoints are `/v1/dev/hello` and `/v1/dev/telemetry` | Superseded by 0007 and 0008 |
| `0006-postgresql-functions-for-api-operations.md` | Registration and listing live in PostgreSQL functions | Superseded by 0009 |
| `0007-unified-tauri-node.md` | One Tauri Node combines desktop client and server modes | Accepted |
| `0008-mvp-plain-http-no-auth.md` | MVP has no accounts, passwords, or traffic encryption | Accepted (provisional) |
| `0009-sqlite-default-postgres-optional.md` | SQLite by default, PostgreSQL through `DATABASE_URL`, portable schema, Nodes table | Accepted |
| `0010-device-clock-ids-payload-flattening.md` | Device timestamps, payload records, RAM queue | Accepted |
| `0011-primary-node-nvs.md` | Compiled primary Node fallback and NVS override, separate NVS-clear firmware | Accepted |
| `0012-device-http-transport-and-kconfig.md` | Device hello and telemetry use HTTP/1.1 JSON on 45454; firmware settings use Kconfig | Accepted |
| `0013-ipv6-and-static-addressing.md` | Separate IPv4/IPv6 primary Node and device addresses; shared DHCP/RA toggle; static addresses disable matching auto-configuration | Accepted |

## Template

```markdown
# ADR NNNN: Title

- Status: Accepted | Accepted (provisional) | Superseded
- Date: YYYY-MM-DD

## Context

What problem or constraint led to the decision?

## Decision

What was chosen?

## Consequences

What becomes easier, what limitations are accepted, and what must be revisited?
```
