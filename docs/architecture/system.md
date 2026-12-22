# System architecture

## Purpose

open-iot combines centralized coordination with direct local control. The server owns identity, device metadata, presence, and telemetry. Devices and clients can also communicate directly without routing control through the server.

This document describes architecture for **Stage 1**, the current implementation target. Stage 1 is centralized only.

## Stage 1 scope

Stage 1 includes:

- A server that runs continuously on a home server, for example a small x86 machine or Raspberry Pi.
- One server process per deployment/domain. Separate locations such as an office or greenhouse are modeled as rooms, not separate servers.
- Multiple users through per-device ownership. There is no server administrator role and no sharing UI yet.
- Device registration, periodic heartbeats, and optional telemetry in the same heartbeat request.
- A client API for listing device metadata visible to the authenticated user.
- Direct client-to-device snapshots and state updates.
- Per-device encryption keys using self-signed certificates.
- The weather widget showing readings from the first two devices: an indoor and an outdoor thermometer. Both thermometers use the same kind and contribute to one widget.

Stage 1 explicitly excludes:

- Scenarios; the table and visual placeholders exist, but the feature is inactive.
- Sharing devices with other users, role management, device deletion, and ownership transfer.
- Server-to-device control through heartbeat responses.
- IPv6, UDP transport, telemetry validation, charts, and automatic frontend refresh.
- Decentralized operation.

Future items are tracked in [roadmap.md](roadmap.md).

## Actors

| Actor | Role |
| --- | --- |
| Server | Stores users and devices in PostgreSQL, stores presence in memory or Redis, accepts device requests, serves the frontend and client API, and exposes metadata for direct control. It never initiates a connection to a device in Stage 1. |
| Device | ESP32-based self-made device. On boot it registers with the server, then periodically sends heartbeats with optional telemetry. It also runs a small HTTPS server for direct client requests and stores its own state and keys. |
| Client | The user's browser running the SvelteKit single-page application. It authenticates through the external auth service, obtains device metadata from the server, and talks directly to devices when it can reach them. |
| External auth service | Separate project outside this repository. It authenticates users and ensures every request reaching the API has a valid identity placed in `X-User-Email`. |

The server does not verify JWTs itself. If a request reaches the API, it is assumed to be authenticated by the upstream service. See [security.md](security.md).

## Triangular data flow

```text
                 registration, heartbeat, telemetry
        Device ---------------------------------------> Server
          ^                                              |
          |                                              | frontend + device metadata
          |                                              v
          |                                          Client
          +------------------------------------------- direct snapshot / state update
```

### Device to server

1. On every boot the device sends the same registration request with its factory-assigned id, reported IP address, public key, owner email, and descriptive metadata.
2. The server creates the device if the id is new, or updates the existing row if the device is already known. It also marks the device as recently seen.
3. The device sends a heartbeat every `HEARTBEAT_INTERVAL_SECONDS`. Every `TELEMETRY_EVERY_N_HEARTBEATS` heartbeats, the request also carries a telemetry dictionary.
4. The server records presence for each heartbeat. If telemetry is present and accepted, it inserts one telemetry row.
5. Stage 1 heartbeat responses always have an empty body. A future response may carry parameters for remote control; see the roadmap.

The device never buffers telemetry in centralized mode. If the server is unavailable or rejects a packet, the device ignores the failure and tries again on the next schedule.

### Server to client

The server serves the single-page frontend and the authenticated client API. The client API returns only device metadata: id, IP, public key, name, kind, room, last-seen time, and online flag. It does not store or return device state or current telemetry.

The client determines which devices it may see through ownership links. New devices are linked to the owner defined in the device registration payload.

### Client to device

The client uses the device IP, port, and public key from the server to call the device's own HTTPS API directly. The device returns a snapshot containing `state` and `telemetry`; it may also accept partial `state` updates.

The server is not involved in this request. It does not know the device's current state and cannot determine whether the client can reach a specific device. The frontend combines server presence with its own direct request results to display status colors. See [state-and-presence.md](state-and-presence.md).

Direct control only works when the client has network reachability to the device. Devices behind NAT remain reachable to the server for outbound heartbeats but are usually unreachable directly from a remote client.

## Persistence and ephemeral data

| Data | Storage | Notes |
| --- | --- | --- |
| Users, ownership links | PostgreSQL | Created from device registration email |
| Devices | PostgreSQL | Identity, reported IP, public key, metadata |
| Telemetry | PostgreSQL | Server timestamp plus arbitrary JSON dictionary |
| Scenarios | PostgreSQL | Reserved, unused in Stage 1 |
| Presence / last seen | Memory or Redis | Chosen by `REDIS_URL`; lost on server restart when memory is used |
| Device state | Device only | Never sent to or stored by the server |
| Device private key | Device only | Generated before flashing |

No server-side desired state or command queue exists in Stage 1.

## Frontend

The frontend is a single-page application. The main page shows a device list, a combined weather/temperature widget, and a scenarios list placeholder. Device cards support a quick power toggle and open a modal on secondary click/long press. The modal is selected by `kind`; unknown kinds use the generic switch modal. Details are in [frontend/README.md](../frontend/README.md).

The current frontend code is visual-only. Scripts, demo data, and types in `web/src/lib/stores.ts` are not contracts.

## Related documents

- [state-and-presence.md](state-and-presence.md)
- [security.md](security.md)
- [configuration.md](configuration.md)
- [roadmap.md](roadmap.md)
- [API overview](../api/README.md)
- [Database overview](../database/README.md)
