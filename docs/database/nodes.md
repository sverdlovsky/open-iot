# Nodes

## `Nodes`

| Column | Type | Constraints | Meaning |
| --- | --- | --- | --- |
| `id` | `TEXT` | primary key | Node identifier used to reference the Node from devices and future sync data. |
| `ip` | `INET` / `TEXT` | not null | Known Node address; the local Node uses loopback when no network address is known. |
| `cat` | timestamp | not null, default current time | First time the Node was added to this database. |

## Current use

- The local Node has a row in its own database.
- Every device belongs to one primary Node through `Devices.node`.
- The Nodes table is also the place where synchronized Nodes will be recorded. In MVP, synchronization and node-list exchange are not implemented.
- The Node list is expected to be shared among synchronized Nodes in the future. Any add/remove of a Node will trigger group-key rotation once encryption is implemented.

## Identity and addressing

- Node ids are text identifiers generated when a Node database is initialized. The exact generation format is provisional and must be unique enough for future synchronization.
- Network communication with Nodes uses the standard Node port `45454`. Broadcast discovery also uses `45454`; receiving Nodes decide whether to answer.
- `ip` is informational and is refreshed when Nodes learn about each other. It is not unique and may be null for a local Node whose address is not known yet.

## Future fields

Synchronization may add fields for Node addresses, public metadata, or last-known availability. None are defined yet; see [roadmap.md](../architecture/roadmap.md).
