# Security and trust boundaries

## Trust boundary summary

| Path | Authentication | Trust anchor |
| --- | --- | --- |
| Client to server API | External auth service | `X-User-Email` header injected by upstream |
| Device to server API | Shared device token | `Authorization: Bearer <DEVICE_API_TOKEN>` |
| Client to device direct API | Device certificate validation by client | Per-device public key distributed by server |

The server has three separate surfaces:

- frontend/static assets;
- client API at `https://api.${DOMAIN}`;
- device API at `https://dev.api.${DOMAIN}` or `https://${DOMAIN}/api/dev`.

Client and device routes must not share authentication middleware.

## Client authentication

Authentication and authorization are handled by a separate project outside this repository. That project validates JWTs and adds `X-User-Email` to requests that reach the API. The API reads the header and does not validate JWTs itself.

Consequences:

- The API must only be reachable through the authenticating proxy, or the proxy must strip any client-supplied `X-User-Email` and inject the verified value. Exposing the API directly would allow identity spoofing.
- A request without the header is not an authenticated client request and should be rejected by the API (for example with `401`).
- There is no separate admin account or server-wide administrator role. Each device has an owner link created from the owner email supplied during registration.
- Multiple users are supported. A user sees only devices linked to their email. Sharing and role delegation are outside Stage 1.
- Email matching is case-insensitive through the database unique index on `lower(email)`.

## Device authentication

All device-to-server endpoints use one shared password-like token, `DEVICE_API_TOKEN`, configured on the server and provisioned into every device during flashing. It is sent as an `Authorization: Bearer` header, never in a query parameter. The token is not per-device and cannot be rotated in Stage 1 because rotation would require updating every device.

This token grants access to all device API operations, including registration and telemetry. It is the same concept as a Wi-Fi password for the device-facing server API: possession grants access. Passing the token is the only device authentication; the server does not verify a device signature or per-device secret.

Known limitations to keep in mind when changing this design:

- Anyone who obtains the token can register or update devices and submit telemetry.
- Compromise requires reflashing or updating devices to recover.
- A per-device credential, rotation, revocation, and signed device requests are deferred to the roadmap.

## Device ownership and metadata exposure

During registration the device declares `owner_email`. If no user with that email exists, the server creates one with role `owner`; the device is linked to that user. No administrator approval or email confirmation step exists. The device's possession of the shared device token is treated as sufficient confirmation.

The server returns device metadata only to users with a matching ownership link. This hides IP addresses and public keys from unrelated users. It is not a network firewall: a device that listens on a reachable address can still be contacted by anything on that network.

## Device encryption and keys

Stage 1 uses per-device encryption with self-signed certificates:

- A key pair is generated before the device is flashed.
- The private key stays on the device and is never sent to the server.
- On registration/boot the device sends its public key to the server.
- The server stores the key in `Devices.pub_key` and returns it to authorized clients with other device metadata.
- The client uses the public key to validate the device's self-signed certificate when making a direct HTTPS request.
- The device API allows direct requests without an extra device id check; the intended gate is successful key validation.

Important limits of this approach:

- TLS with a device certificate authenticates the **device to the client**, not the client to the device. A public key is not a secret. Network access to the device plus its address is enough to attempt a direct request unless the device implements an additional client check.
- Stage 1 relies on the server withholding device addresses and public keys from users without ownership links plus local network boundaries. Anyone on the same network who learns the address and public key may be able to send direct requests.
- Browsers do not automatically trust self-signed certificates. A direct fetch from an HTTPS frontend to a device with a self-signed certificate may also be blocked by mixed-content or certificate validation rules unless the certificate is trusted or a compatible approach is added. The exact browser trust mechanics are still a known constraint of the provisional design.
- Mutual authentication, client key pairing, signed commands, and key rotation are future work recorded in the roadmap.

No plaintext fallback should be added silently; changing transport security requires updating this document and the roadmap.

## Direct network access and NAT

Devices only initiate outbound connections to the server. The server never dials a device. A client attempts a direct connection using the IP reported by the device.

- A device behind NAT may still reach the server and appear online while the client cannot reach it directly. That is the blue status case.
- The server cannot determine client-to-device reachability and must not claim a device is blue or green.
- Remote control through heartbeat responses is not available in Stage 1. When added, the server response will be the control channel and must be protected against tampering and unauthorized commands.
- Only IPv4 is supported in Stage 1. IPv6 is a roadmap item and is not a security boundary.

## Telemetry handling

- Telemetry payloads are accepted as arbitrary JSON dictionaries in Stage 1. The server does not validate device-kind schemas.
- Payload size and submission frequency are limited by `MAX_TELEMETRY_BYTES` and `TELEMETRY_MIN_INTERVAL_SECONDS`.
- There is no deduplication: retries would create separate rows.
- Device timestamps are not trusted; `cat` uses the database column default `now()`.

## Configuration and secrets

- `DEVICE_API_TOKEN` and `DATABASE_URL` are secrets and must not be committed to the repository.
- The device token is present in firmware and therefore readable by anyone with physical access to the device.
- `X-User-Email` is an assertion from the upstream proxy, not a client secret.
- Redis, when used, holds only ephemeral presence data; it should still follow normal deployment access rules.
