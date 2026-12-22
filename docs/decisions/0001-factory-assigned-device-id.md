# ADR 0001: Factory-assigned device id

- Status: Accepted (provisional)
- Date: 2026-12-22

## Context

A device can be fully re-flashed in the field. It must remain the same device row in the database so that ownership, telemetry history, and future links survive flashing. The server does not need to generate an identifier on first contact.

## Decision

`Devices.id` is an integer assigned manually during firmware provisioning and sent by the device in every registration. The server upserts by that id.

## Consequences

- Re-flashing does not create a duplicate database row.
- The server trusts the device-supplied id. Uniqueness and collision avoidance depend on provisioning discipline and the shared device token.
- A server-generated id or UUID scheme may replace this later if collision handling or multi-vendor provisioning requires it.
