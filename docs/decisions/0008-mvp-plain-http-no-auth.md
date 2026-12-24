# ADR 0008: MVP has no accounts, passwords, or traffic encryption

- Status: Accepted (provisional)
- Date: 2026-12-24

## Context

The new decentralized Node model removes the central server and its accounts. MVP only needs the outdoor thermometer path: device sends temperature to a Node, Node stores it in SQLite, and the weather widget displays it from the database. Encryption and synchronization are large features that should not block this path.

## Decision

Remove the external auth integration, `X-User-Email`, users, owners, `DEVICE_API_TOKEN`, device public keys, self-signed certificates, HTTPS on devices, and Redis presence. The Node serves HTTP on `4545`, devices expose `/health` on `80` and direct traffic on `54545`, and Nodes use `45454`. No traffic is encrypted in MVP. Group-key symmetric encryption is the next queued feature.

## Consequences

- Anyone who can reach port `4545` can use the Node API and UI; an operator may optionally put `4545` behind nginx or another HTTPS reverse proxy.
- Ports `45454` and `54545` are plaintext until encryption is implemented; they must stay on trusted networks.
- Group-key encryption will cover `45454` and `54545` including synchronization and control, but not `4545` or device port `80`.
- Account redesign is postponed indefinitely; synchronization groups replace accounts.
