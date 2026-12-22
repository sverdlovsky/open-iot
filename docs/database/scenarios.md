# Scenarios

`Scenarios` is a placeholder table for a feature outside Stage 1.

## `Scenarios`

| Column | Type | Constraints | Meaning |
| --- | --- | --- | --- |
| `id` | `SERIAL` | primary key | Scenario id. |
| `name` | `TEXT` | not null | Display name. |
| `kind` | `TEXT` | not null | Scenario kind/icon/type placeholder. |
| `cat` | `TIMESTAMPTZ` | not null, default `now()` | Creation time. |

## Current status

- No endpoints read or write scenarios in Stage 1.
- The frontend shows a visual scenario list, but it is not connected to a working feature.
- There are no tables for triggers, actions, schedules, or device/user links for scenarios yet.
- Execution location is undecided because a centralized server may not be able to reach NATed devices directly.

See [roadmap.md](../architecture/roadmap.md) for the deferred design notes.
