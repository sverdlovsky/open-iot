# ADR 0003: Device certificates and public keys

- Status: Accepted (provisional)
- Date: 2026-12-22

## Context

Clients need to talk to devices directly with encryption. Devices are flashed in advance, so keys can be generated before flashing. The client needs a way to recognize the device it was told about by the server.

## Decision

Each device gets a private/public key pair before flashing. The private key stays on the device. On registration the public key is sent to the server, stored in `Devices.pub_key`, and returned to authorized clients with device metadata. The device serves direct requests over HTTPS with a self-signed certificate and the client validates the certificate against the stored public key. Explicit device id validation in direct requests is removed because the key is intended to gate access.

## Consequences

- Encrypted direct transport is available without a public CA.
- Browsers may reject self-signed device certificates unless the trust path is handled; this remains a known limitation.
- A TLS server certificate authenticates the device to the client, not the client to the device. Anyone who learns the address and public key may still send direct requests. Access control currently relies on network boundaries and the server only distributing metadata to owners.
- Mutual authentication, pairing, and key rotation need a later decision.
