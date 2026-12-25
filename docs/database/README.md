# Database overview

Each Node owns its durable data. By default a Node stores everything in a local SQLite database. When `DATABASE_URL` is set, it uses PostgreSQL instead. The PostgreSQL schema is `.config/postgres/init.sql`; the SQLite schema is `.config/sqlite/init.sql`.

There is no migration framework in place yet. Schema changes must be reflected in both initialization files and these documents.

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
        timestamptz cat
    }

    Telemetry {
        bigint cat PK
        int device FK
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
| JSON fields (`payload`) | JSON text | `JSONB` |
| Entity creation time (`cat`) | UTC timestamp text | `TIMESTAMPTZ` |
| Telemetry device time (`cat`) | `INTEGER` Unix microseconds | `BIGINT` Unix microseconds |
| Foreign keys | Enabled per connection | Native constraints |
| Device hello, telemetry, listing | SQL queries in Rust | PostgreSQL functions in `init.sql` |

Rust exposes the same domain operations for both engines, but each engine uses its own queries. PostgreSQL keeps write workflows, latest-telemetry aggregation, and temperature lookup in SQL functions. SQLite executes equivalent SQL directly.

## Tables

| Table | Purpose | MVP active |
| --- | --- | --- |
| `Nodes` | Known Nodes, including the local Node and future synchronized Nodes | Yes |
| `Devices` | Device identity, primary Node link, reported address, and metadata | Yes |
| `Telemetry` | Stored measurement dictionaries keyed by device timestamp | Yes |
| `Scenarios` | Reserved scenario metadata | No, placeholder |

Detailed files:

- [nodes.md](nodes.md)
- [devices.md](devices.md)
- [telemetry.md](telemetry.md)
- [scenarios.md](scenarios.md)

## Schema conventions

- Table names are capitalized as in the existing schema. Column names are lowercase.
- `cat` is the conventional time column. In entity tables (`Nodes`, `Devices`) it is a creation timestamp. In `Telemetry` it is the device-provided measurement time in Unix microseconds.
- Primary keys are explicit. Device ids are supplied by provisioning. `Telemetry.cat` is the primary key.
- `kind` and `room` are `TEXT`; `kind` is free-form.
- Foreign keys use explicit deletion behavior. Telemetry is deleted with its device. Device-to-Node links restrict Node deletion.
- Timestamps for entity creation are UTC values. Telemetry timestamps are Unix timestamps in microseconds produced by the device.

## What is intentionally absent

There are no users, accounts, ownership links, roles, tokens, device public keys, certificates, desired-state queues, or presence tables. Device metadata (`ip`, `name`, `kind`, `room`) is the database state representation and is updated by `hello`. Synchronization group tables are not designed yet.

## Cross-table invariants

- Every device references one primary Node.
- Telemetry rows belong to a device and are deleted with it.
- A telemetry row is identified by its device-provided `cat` timestamp.
- Device IP values are not unique.
- `last_seen` is derived from the latest `Telemetry.cat` for the device, not stored separately.

## Changing the schema

1. Update `.config/postgres/init.sql` and `.config/sqlite/init.sql`.
2. Update `database/README.md` and the owning table document.
3. Update affected protocol and architecture documents.
4. Record provisional or architectural tradeoffs in an ADR.
