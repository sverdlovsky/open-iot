# Database overview

PostgreSQL 19 is used for durable data. The current schema definition is `.config/postgres/init.sql`. There is no migration framework in place yet; changes to `init.sql` must be reflected in these documents.

## Entity relationships

```text
Users 1 ─── * Device_User_Links * ─── 1 Devices
                                      │
                                      └── 1 ─── * Telemetry

Scenarios (standalone, unused in Stage 1)
```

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
