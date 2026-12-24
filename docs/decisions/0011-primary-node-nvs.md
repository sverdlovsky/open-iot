# ADR 0011: Primary Node fallback in firmware and NVS override

- Status: Accepted
- Date: 2026-12-24

## Context

A device needs an initial Node address before it can receive configuration. Devices may later be moved to another Node, including remotely, without building custom firmware. Clearing the stored configuration must still be possible.

## Decision

Compile a default primary Node address into the firmware. On boot, if the NVS primary Node value is empty, copy the compiled value into NVS. If NVS already has a value, ignore the compiled value. To reset NVS, flash a separate simple firmware, then flash the main firmware again. Future hello responses will return the known Node list so devices can switch Nodes if their primary is unavailable.

## Consequences

- A fresh device knows which Node to contact after flashing.
- A reassigned device keeps its NVS Node target across main-firmware updates and ignores the compiled fallback.
- Resetting ownership/address requires the explicit two-step NVS-clear firmware flow.
- Node reassignment through hello and Node lists is still a queued feature.
