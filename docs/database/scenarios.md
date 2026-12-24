# Scenarios

`Scenarios` is a placeholder table for a feature outside MVP.

## `Scenarios`

| Column | Type | Constraints | Meaning |
| --- | --- | --- | --- |
| `id` | `SERIAL` | primary key | Scenario id. |
| `name` | `TEXT` | not null | Display name. |
| `kind` | `TEXT` | not null | Scenario kind/icon/type placeholder. |
| `cat` | timestamp | not null, default current time | Creation time. |

## Current status

- No endpoints read or write scenarios in MVP.
- The frontend shows a visual scenario list, but it is not connected to a working feature.
- There are no tables for triggers, actions, schedules, Node links, or device links for scenarios yet.
- Execution location is undecided because a Node may not be able to reach NATed devices directly.

See [roadmap.md](../architecture/roadmap.md) for deferred notes.
