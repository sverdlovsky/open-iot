# ADR 0002: Shared device API token

- Status: Superseded by ADR 0008
- Date: 2026-12-22

## Context

Stage 1 needs a simple authentication mechanism that every device can use for registration, heartbeats, and telemetry. Devices are provisioned with server connection details before they ever contact the server.

## Decision

Every device uses the same bearer token from `DEVICE_API_TOKEN` for all device-facing endpoints. The token is configured on the server and written into firmware. It is not rotated in Stage 1.

## Consequences

- Provisioning is simple and works identically for all devices.
- Compromise of one device reveals access to all device API operations, and revoking access means changing every device.
- Per-device credentials, rotation, and revocation are future work recorded in the roadmap.
