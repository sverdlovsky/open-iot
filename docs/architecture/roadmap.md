# Roadmap and deferred ideas

This file collects work that is intentionally outside Stage 1 and ideas that should not be lost. Nothing here is implemented unless another document explicitly says so.

## Remote control through heartbeat responses

In Stage 1 the server never initiates a connection to a device and heartbeat responses are always empty. The device can still be behind NAT while reaching the server outbound.

Planned direction:

- A heartbeat normally returns `200` with an empty body.
- When the server has pending control parameters for the device, it returns a non-empty payload in the heartbeat response.
- The device applies the received parameters. Its next heartbeat/registration can reflect the new state.
- This provides remote management for devices the client cannot reach directly, including devices shown as blue.
- Further development should decide how pending changes are stored, delivered once or repeatedly, conflicted, and authenticated.

The blue status was originally described as "server can control it, changes apply on the next heartbeat" for this future mode. Until this exists, blue only means the direct client path is unavailable.

## Decentralized mode

Decentralized operation is not abandoned, only deferred. The project has moved far from the original design, so details need revisiting.

Working idea:

- In decentralized mode there is no centralized telemetry storage.
- Each device accumulates 24 hours of telemetry locally and exposes it as raw data on request for charting.
- A pairing endpoint may replace some remote-control flows; it would close after the client-device connection is configured.
- Centralized mode remains the opposite: devices do not accumulate measurements locally and send each sample immediately.

## Scenarios

Scenarios are not part of Stage 1. The `Scenarios` table and the visual scenario list exist as placeholders.

Future work must define:

- triggers and actions, which are not modeled yet;
- where scenarios execute, since the server cannot reach a NATed device directly;
- how scenarios interact with direct control and future heartbeat-delivered control;
- ownership and sharing of scenarios.

## Sharing and roles

- An owner can later grant another user access to a device.
- Adding a user who does not exist should create that user from the supplied email, just like device registration does.
- The owner will choose roles for delegated users; the role model is not designed yet.
- Sharing and role management are outside Stage 1.

## Device lifecycle

- Device deletion is planned but outside Stage 1.
- Ownership transfer and unlinking should be designed together with deletion and key handling.
- A device remains the same database row across re-flashing because `Devices.id` is factory-assigned.

## Device identity and security hardening

- Replace the shared `DEVICE_API_TOKEN` with per-device credentials.
- Add token/credential rotation and revocation.
- Add proper authentication of clients to devices (for example pairing or mutual TLS), rather than relying only on a device certificate and restricted distribution of its public key.
- Add signed commands for future heartbeat-response control.
- Revisit device key generation/rotation policy and browser handling of self-signed device certificates.
- The current owner's email is provisioned at flashing time; `Users.name` is derived from the local part of the email.
- Other authentication methods beyond upstream `ext_authz` with `X-User-Email` are planned at the end of the roadmap. Client authentication is delegated to that external service for now.

## Network and transport

- IPv6 support. An IPv6-only system was considered for reaching devices across subnets but was set aside because IPv6 availability is limited and the security implications were undesirable. It may be revisited as an additional option.
- UDP transport. `USE_UDP=true` intentionally panics in Stage 1; HTTPS over TCP is the only implemented transport.

## Device kinds and capabilities

- Devices may advertise capabilities so the server and frontend can understand supported operations without hardcoding every kind.
- Free-form `kind` remains the current model. Frontend uses a kind-specific modal when one exists and falls back to the generic switch modal otherwise.
- Capability schemas and per-kind validation are ideas for later.

## Telemetry, charts, and retention

- Telemetry validation is deferred until charts are added; payload schemas will depend on the kind and chart type.
- Charts are planned per device. Parsing telemetry will depend on the requested chart.
- Telemetry retention and partitioning are not implemented; the current table is not partitioned.
- Telemetry currently uses arbitrary JSONB payloads and server-generated timestamps.
- In centralized mode failed telemetry is intentionally dropped; no local buffering is planned.

## Frontend behavior

- Automatic data refresh roughly once per minute is planned; Stage 1 uses manual page refresh.
- After a direct state change, other clients see it only after refreshing. Real-time synchronization is not designed yet.
- The weather widget currently covers the indoor/outdoor thermometer idea. A separate external weather/forecast provider is not defined yet.
- The scenarios UI remains non-functional until the scenario model exists.

## Operations

- Multiple server instances are not required. If an administrator chooses to run several instances, Redis is recommended for shared presence.
- Presence in memory intentionally becomes red/offline after a restart; this is accepted behavior.
- Moving telemetry to partitioned tables and adding retention jobs are future database work.

## Ideas not yet scheduled

- Device-provided capability descriptions for dynamic UI and validation.
- A pairing endpoint for decentralized client-device setup.
- Server heartbeat response used as a general remote configuration channel, including changing `HEARTBEAT_INTERVAL_SECONDS` and `TELEMETRY_EVERY_N_HEARTBEATS`.
- Additional authentication backends beyond the external auth service.
