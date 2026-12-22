# Deployment

## Topology

A deployment runs one server process for one owner/domain. Separate homes, offices, or greenhouses are represented as rooms on the same server, not as separate deployments. Multiple users are supported through ownership links, not through separate server instances.

The server process:

- listens for client traffic and serves the SvelteKit frontend;
- serves the client API at `https://api.${DOMAIN}`;
- serves the device API at `https://${DOMAIN}/api/dev` or `https://dev.api.${DOMAIN}` depending on `DEVICE_API_USE_SUBDOMAIN`;
- connects to PostgreSQL using `DATABASE_URL`;
- optionally connects to Redis using `REDIS_URL` for presence.

The server never connects to a device. Devices initiate outbound HTTPS requests to the server, and clients initiate direct HTTPS requests to devices.

## Reverse proxy and authentication

- The external auth service validates client JWTs and injects `X-User-Email`.
- Client API routes must only be reachable through the proxy path that enforces authentication and overwrites any client-supplied `X-User-Email`.
- Device API routes are separate and require `Authorization: Bearer <DEVICE_API_TOKEN>`; they must not be behind the human-user auth flow.
- Use the two host styles described in [configuration.md](../architecture/configuration.md). Ensure proxy routing matches `DEVICE_API_USE_SUBDOMAIN`.
- Terminate public TLS at the reverse proxy. Devices themselves use pre-flashed per-device certificates and keys for direct client access.
- Do not expose the Axum API directly to untrusted networks without the proxy, because it trusts the injected email header.

## Database initialization

The current schema source is `.config/postgres/init.sql`. Apply it to a clean PostgreSQL 19 database. No migration framework is selected yet; if the schema changes, update `init.sql` and the database documents. Telemetry is not partitioned and has no automatic retention.

## Presence storage

- Without `REDIS_URL`, presence is in memory. Restarting the process makes all devices appear offline (red) until their next heartbeat or registration.
- With `REDIS_URL`, presence is shared and survives process restarts while entries remain valid.
- A single process is sufficient. If an administrator runs multiple instances, Redis is recommended; no special clustering code is required.
- Presence is ephemeral and does not need database backups.

## Secrets and configuration

Configure `DOMAIN`, `DATABASE_URL`, and `DEVICE_API_TOKEN` as secrets/environment variables. Device firmware must be provisioned with the same `DEVICE_API_TOKEN`, the full `SERVER_URL`, owner email, device metadata, heartbeat settings, and pre-generated keys. See [configuration.md](../architecture/configuration.md) for defaults and startup validation.

Startup must fail if required variables are invalid, if both IPv4 and IPv6 listeners are disabled, or if `USE_UDP` is enabled while UDP is unsupported.

## Network requirements

- The server must be reachable by devices and clients over HTTPS 24/7.
- Devices need outbound HTTPS access to the server API base.
- Clients need network reachability to each device's IPv4 address and `DEVICE_HTTPS_PORT` for direct control. NAT or subnet isolation will produce the blue status even if heartbeats reach the server.
- Devices do not need to accept connections from the server.

## Browser and device certificate note

Direct device access uses self-signed certificates whose public key is distributed through the server. Browsers may reject self-signed or mixed-content connections. The provisional trust approach is documented in [security.md](../architecture/security.md); a production-ready trust/pairing mechanism is on the roadmap.

## Backups

Back up PostgreSQL for durable users, devices, telemetry, and the shared schema. Redis/memory presence does not require backup.
