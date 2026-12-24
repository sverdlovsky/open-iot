# Database overview

Each Node owns its durable data. By default a Node stores everything in a local SQLite database. When `DATABASE_URL` is set, it uses PostgreSQL instead. The reference PostgreSQL schema is `.config/postgres/init.sql`; SQLite uses equivalent types and the same logical fields and constraints.

There is no migration framework in place yet. Schema changes must be reflected in `init.sql` when PostgreSQL is used and in the SQLite initialization code, plus these documents.

## Entity relationships

```mermaid
erDiagram
    Nodes ||--o{ Devices : "is primary node for"
    Devices ||--o{ Telemetry : "produces"

    Nodes {
        text id PK
        text ip
        timestamptz cat
    }

    Devices {
        int id PK
        text node FK
        text ip
        text name
        text kind
        text room
        jsonb state
        timestamptz cat
    }

    Telemetry {
        text id PK
        int part PK
        int device PK, FK
        bigint cat
        jsonb payload
    }

    Scenarios {
        int id PK
        text name
        text kind
        timestamptz cat
    }
```

`Scenarios` is intentionally unrelated to the other entities and has no active consumers.

## Engine differences

| Concern | SQLite (default) | PostgreSQL (`DATABASE_URL`) |
| --- | --- | --- |
| JSON fields (`state`, `payload`) | JSON text | `JSONB` |
| Node creation time (`cat`) | UTC timestamp value | `TIMESTAMPTZ` |
| Telemetry device time (`cat`) | Unix timestamp seconds | `BIGINT` Unix timestamp seconds |
| Foreign keys | Enabled per connection | Native constraints |

Rust code should expose the same operations and domain types for both engines. Avoid engine-specific SQL in business logic where a straightforward shared query is possible. PostgreSQL-only functions are no longer part of the API layer; device hello, telemetry insertion, and device listing are implemented through the shared storage operations.

## Tables

| Table | Purpose | MVP active |
| --- | --- | --- |
| `Nodes` | Known Nodes, including the local Node and future synchronized Nodes | Yes |
| `Devices` | Device identity, primary Node link, reported address, metadata, and state representation | Yes |
| `Telemetry` | Stored measurement dictionaries with device-assigned id and timestamp | Yes |
| `Scenarios` | Reserved scenario metadata | No, placeholder |

Detailed files:

- [nodes.md](nodes.md)
- [devices.md](devices.md)
- [telemetry.md](telemetry.md)
- [scenarios.md](scenarios.md)

## Schema conventions

- Table names are capitalized as in the existing schema. Column names are lowercase.
- `cat` is the conventional time column. In entity tables (`Nodes`, `Devices`) it is a creation timestamp. In `Telemetry` it is the device-provided measurement time in Unix seconds.
- Primary keys are explicit. Device ids are supplied by provisioning. Telemetry identity combines device, packet id, and flattened part.
- `kind` and `room` are `TEXT`; `kind` is free-form.
- Foreign keys use explicit deletion behavior. Telemetry is deleted with its device. Device-to-Node links restrict Node deletion.
- Timestamps for entity creation are UTC values. Telemetry timestamps are Unix timestamps in seconds produced by the device.

## What is intentionally absent

There are no users, accounts, ownership links, roles, tokens, device public keys, certificates, desired-state queues, or presence tables. Device state is represented on the device in NVS and mirrored in `Devices.state`; actual device state remains independent of the database. Synchronization group tables are not designed yet.

## Cross-table invariants

- Every device references one primary Node.
- A device has one state dictionary in the database; it is updated by a web state-update request or when the device sends `hello`.
- Telemetry rows belong to a device and are deleted with it.
- A telemetry packet is unique by `(device, id)`; flattened parts are distinguished by `(device, id, part)`.
- Device IP values are not unique.

## Changing the schema

1. Update `.config/postgres/init.sql` and the SQLite initialization code as needed.
2. Update `database/README.md` and the owning table document.
3. Update affected protocol and architecture documents.
4. Record provisional or architectural tradeoffs in an ADR.
