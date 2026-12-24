# Database overview

PostgreSQL 19 is used for durable data. The current schema definition is `.config/postgres/init.sql`. There is no migration framework in place yet; changes to `init.sql` must be reflected in these documents.

## Entity relationships

```mermaid
erDiagram
    Users ||--o{ Device_User_Links : "has access"
    Devices ||--o{ Device_User_Links : "is shared with"
    Devices ||--o{ Telemetry : "produces"

    Users {
        int id PK
        text email UK
        text name
        text role
        timestamptz cat
    }

    Devices {
        int id PK
        inet ip
        text pub_key
        text name
        text kind
        text room
        text vendor
        timestamptz cat
    }

    Device_User_Links {
        int device PK, FK
        int user PK, FK
        text role
        timestamptz cat
    }

    Telemetry {
        timestamptz cat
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

`Users.email` uniqueness is case-insensitive through the expression index `users_email_lower_key` on `lower(email)`. `Scenarios` is intentionally unrelated to the other entities in Stage 1 and has no active consumers.

| Table | Purpose | Stage 1 active |
| --- | --- | --- |
| `Users` | User identity derived from email, created when a device declares an owner or when access is shared in the future | Yes |
| `Devices` | Device identity, reported IPv4 address, public key, and descriptive metadata | Yes |
| `Device_User_Links` | Per-device access links and roles | Yes |
| `Telemetry` | Stored measurement packets from devices | Yes |
| `Scenarios` | Reserved scenario metadata | No, placeholder |

Detailed files:

- [users-and-access.md](users-and-access.md)
- [devices.md](devices.md)
- [telemetry.md](telemetry.md)
- [scenarios.md](scenarios.md)

## Schema conventions

- Table names are capitalized as in the existing schema. Column names are lowercase.
- `cat` is the creation timestamp everywhere. It is `TIMESTAMPTZ NOT NULL DEFAULT now()`. The short name is intentional and should be kept.
- Primary keys are integers. User ids use `SERIAL`; device ids are supplied by provisioning.
- Foreign keys use explicit `ON DELETE CASCADE` where child rows have no meaning without the parent.
- Lists of user-visible choices such as `role`, `kind`, and `room` are `TEXT` for now. `kind` is explicitly free-form; roles are not finalized. Do not add restrictive enums without updating the affected domain documents.
- Timestamps are stored in UTC-capable `TIMESTAMPTZ` and serialized as RFC 3339 UTC in APIs.
- Email uniqueness is enforced case-insensitively through a unique index on `lower(email)`.

## Database functions

The API delegates multi-step writes and device-list JSON formatting to PostgreSQL functions defined in `.config/postgres/init.sql`:

- `device_hello(...)`: upserts a device; for a new device id it also resolves or creates the owner user and creates the `owner` link.
- `device_telemetry(p_device, p_payload)`: stores a telemetry row when `p_payload` is present and validates the device for heartbeat-only requests; an unknown device raises SQLSTATE `23503`.
- `get_devices(p_email, p_presence, p_now_ms, p_offline_timeout_ms)`: returns the complete `{"devices": [...]}` JSONB response, merging presence data passed by the API and formatting `last_seen` as RFC 3339 UTC.

Functions do not supply `cat`; all creation timestamps use the column `DEFAULT now()`.

## What is intentionally absent

Stage 1 has no server-side device state, desired state, command queue, device secrets, sharing invitations, or scenario actions. State lives only on devices. Presence lives in memory or Redis, not in PostgreSQL.

## Cross-table invariants

- A device has exactly one owner link after creation.
- A user is only created as part of device ownership or future sharing; creating a standalone user is not a feature.
- Telemetry rows belong to a device and are deleted with it.
- Device links are deleted with either the device or the user.
- Device IP values are not unique.

## Changing the schema

1. Update `.config/postgres/init.sql` (or the migration mechanism once one exists).
2. Update `database/README.md` and the owning table document.
3. Update any affected endpoint documents and invariants.
4. Record provisional or architectural tradeoffs in an ADR.
