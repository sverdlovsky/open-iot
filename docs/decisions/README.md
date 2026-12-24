# Architectural decisions

This directory records choices that are worth remembering after the code changes. A decision here is not a feature request; future ideas belong in `../architecture/roadmap.md`.

Use an ADR when:

- a choice has meaningful tradeoffs;
- several documents need the same rationale;
- a temporary workaround is accepted knowingly and should be revisited.

Keep each ADR short. State the context, the decision, the consequences, and the status. Use status `Accepted` or `Accepted (provisional)`; add a date when practical. Number files sequentially.

## Index

| ADR | Decision | Status |
| --- | --- | --- |
| `0001-factory-assigned-device-id.md` | Device id is assigned at the factory/firmware and is stable across re-flashing | Accepted (provisional) |
| `0002-shared-device-api-token.md` | All device-facing endpoints use one shared bearer token | Accepted (provisional) |
| `0003-device-certificates-and-public-keys.md` | Devices use pre-flashed key pairs and self-signed HTTPS certificates; clients verify the public key distributed by the server | Accepted (provisional) |
| `0004-ephemeral-presence.md` | Presence is stored in memory or Redis, not PostgreSQL | Accepted (provisional) |
| `0005-device-hello-telemetry-endpoints.md` | Canonical device endpoints are `/v1/dev/hello` and `/v1/dev/telemetry`; telemetry carries id in body and uses the Authorization header token | Accepted |
| `0006-postgresql-functions-for-api-operations.md` | Registration, telemetry insertion, and device-list JSON formatting live in PostgreSQL functions | Accepted |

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
