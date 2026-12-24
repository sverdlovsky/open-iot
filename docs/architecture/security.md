# Security and trust boundaries

## MVP trust model

MVP has no authentication, accounts, passwords, tokens, certificates, or traffic encryption. It trusts the local network and any client that can reach the Node HTTP port. This is intentional for the first MVP focused on the outdoor thermometer path.

| Surface | Protection in MVP | Notes |
| --- | --- | --- |
| Node HTTP `4545` | None | `/` serves SPA, `/api/...` exposes Node API, `/health` returns `200`. |
| Node network `45454` | None | Device hello/telemetry and future Node synchronization. |
| Device API `54545` | None | Direct state and control traffic from clients/Nodes. |
| Device `/health` `80` | None | Plain liveness endpoint returning `200`. |

There is no `X-User-Email`, JWT validation, `DEVICE_API_TOKEN`, per-device public key, self-signed TLS certificate, or server password in the new architecture. Those were removed together with accounts and the old central server model.

## Network exposure

- Port `4545` serves the Node API and web UI over HTTP. Anyone who can reach it can view and change device state. If protection is needed, the operator can put `4545` behind nginx or another reverse proxy that terminates HTTPS. This does not change device protocols, and account redesign is postponed indefinitely.
- Ports `45454` and `54545` are network-local and plaintext in MVP. Broadcast requests can be sent by any participant; Nodes and devices decide whether to answer.
- Port `80` on a device exposes only `/health` and should not carry control traffic.
- Do not expose `45454`, `54545`, or device port `80` to untrusted networks while encryption is absent.

## Device ownership and identity

- There are no users or owners. A device belongs to its primary Node through `Devices.node`.
- A device id is factory-assigned and stable across re-flashing. Any device knowing a Node address can send `hello` in MVP because there is no authentication.
- The primary Node address is built into firmware as a fallback and copied to NVS when NVS is empty. NVS takes precedence once set. Clearing NVS requires a separate simple firmware; after that the main firmware can be flashed again.
- A Node stores its known Nodes in the `Nodes` table. Future synchronization shares device lists among Nodes, and every synchronized Node gets all devices of the other Nodes. There is no per-user access control.

## Queued group-key encryption

Encryption is the next feature after basic device-Node communication. It is not implemented in MVP.

Planned design:

- The first Node generates a symmetric group key.
- The key is distributed to all devices in the group.
- Synchronization creates a new group key; Node-list changes also rotate the key. The new key is applied everywhere.
- Old keys are retained on Nodes and devices so a device that was offline during a rotation can later decrypt/synchronize.
- All traffic on ports `45454` and `54545` is encrypted and requires the current key, including synchronization, parameter updates, and broadcast discovery requests.
- Encryption does not cover `4545` HTTP or device `/health` on port `80`.

Security properties and limits of this queued design:

- A shared symmetric key means every Node and device in the group can encrypt and decrypt group traffic. It is not per-node authentication.
- Key distribution and retention of old keys must be handled carefully; a device with an old key remains able to decrypt older traffic.
- The mechanism protects traffic on `45454` and `54545`, not the browser-to-Node `4545` connection. Use a reverse proxy for HTTPS there.
- Mbed TLS is the planned TLS implementation for ESP32 devices.
- No packet-level encryption exists on `4545` or port `80`.

## Telemetry and state risks

- In MVP a device or Node can send arbitrary telemetry payloads without authentication. Payloads are stored without kind validation.
- Duplicate telemetry is limited by the `(device, id, part)` primary key, but a malicious participant with the group key in the future could still submit arbitrary ids.
- The database state mirror is not authoritative. Actual device state lives in NVS and can differ from the database until `hello` or a successful update.
- Firmware update through a Node with automatic parameter transfer is a future idea and must be designed with authentication before being exposed beyond a trusted local network.
- Remote control of NATed devices through telemetry responses is planned; it needs authentication/encryption before deployment outside a trusted network.

## What changed from the old model

Removed: central server deployment, external auth service integration, `X-User-Email`, user/owner tables, `DEVICE_API_TOKEN`, device public keys, self-signed certificates, HTTPS device access, and Redis presence. See [roadmap.md](roadmap.md) and the decisions directory for superseded records.
