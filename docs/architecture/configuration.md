# Configuration

All setting names are written in uppercase. Names in this document are the canonical names used by code, documentation, and firmware.

## Server environment

| Variable | Type | Default | Meaning |
| --- | --- | --- | --- |
| `DOMAIN` | string | required | Public base domain of the deployment, without scheme, for example `example.com`. Used to build API addresses and related URLs. |
| `DATABASE_URL` | string | required | PostgreSQL connection string. |
| `DEVICE_API_TOKEN` | string | required | Shared password for every device-facing endpoint, covering registration, heartbeats, and telemetry. |
| `LISTEN_IPV4` | boolean | `true` | Bind IPv4 listeners. |
| `LISTEN_IPV6` | boolean | `true` | Bind IPv6 listeners. Setting both listen flags to false is invalid and must fail at startup. |
| `REDIS_URL` | string | unset | Redis connection string for presence storage. When unset, presence is stored in process memory. |
| `DEVICE_API_USE_SUBDOMAIN` | boolean | `false` | Selects the device API host style. `false` uses the single-host path form; `true` uses the separate `dev.api` subdomain. |
| `DEVICE_OFFLINE_TIMEOUT_SECONDS` | integer | `900` | A device is online when its last-seen time is within this many seconds. |
| `MAX_TELEMETRY_BYTES` | integer | `4096` | Maximum accepted telemetry payload size. |
| `TELEMETRY_MIN_INTERVAL_SECONDS` | integer | `60` | Minimum interval between accepted telemetry payloads from one device. |

### API address resolution

Client API is always on the `api.${DOMAIN}` host:

```text
https://api.${DOMAIN}/v1/...
```

Device API has two modes:

| `DEVICE_API_USE_SUBDOMAIN` | Device API base | Full example |
| --- | --- | --- |
| `false` (default) | `https://${DOMAIN}/api/dev` | `https://example.com/api/dev/v1/dev/hello` |
| `true` | `https://dev.api.${DOMAIN}` | `https://dev.api.example.com/v1/dev/hello` |

The device firmware receives the complete base address in `SERVER_URL` with scheme and, in single-host mode, the `/api/dev` prefix. It always appends versioned endpoint paths itself.

Booleans accept only explicit true/false representations defined by the implementation. Invalid values, missing required variables, an empty `DEVICE_API_TOKEN`, or both listen flags disabled must fail at startup rather than silently choosing a default.

## Device firmware settings

These values are provisioned before flashing or configured on the device. The first group is required to identify and connect the device.

| Setting | Type | Default | Meaning |
| --- | --- | --- | --- |
| `SERVER_URL` | string | required | Full server API base URL including scheme and path prefix when required. Examples: `https://example.com/api/dev`, `https://dev.api.example.com`. No trailing slash. |
| `DEVICE_API_TOKEN` | string | required | Shared token for all device-facing server endpoints. |
| `DEVICE_ID` | integer | required | Factory-assigned device id. Stable across re-flashing so the same database row is updated. |
| `OWNER_EMAIL` | string | required | Owner email sent during registration. Used to create or resolve the owner account. |
| `DEVICE_NAME` | string | required | Human-readable device name sent during registration. |
| `DEVICE_KIND` | string | required | Free-form device kind, for example `thermometer`. |
| `DEVICE_ROOM` | string | optional | Room name used for grouping in the UI. |
| `HEARTBEAT_INTERVAL_SECONDS` | integer | `60` | Delay between heartbeats. Future server responses may adjust it remotely. |
| `TELEMETRY_EVERY_N_HEARTBEATS` | integer | `5` | Every Nth heartbeat includes telemetry. |
| `USE_UDP` | boolean | `false` | Transport choice placeholder. Stage 1 implements HTTPS over TCP only. Setting this to `true` must panic/fail fast so UDP support is not forgotten. |
| `DEVICE_HTTPS_PORT` | integer | `443` | Port of the device's direct HTTPS server used by clients. This is provisional because clients currently derive the URL from the IP and this fixed/default port. |

The device key pair is provisioned before flashing. The private key remains on the device; the public key is included in registration. Key pair settings are not passed to the server as environment variables.

## Timing example

With defaults:

- heartbeat at each 60-second interval;
- telemetry attached to every fifth heartbeat, roughly every 5 minutes;
- server declares the device offline after 15 minutes without registration or heartbeat.

Changing these values in firmware affects new requests. Remote adjustment through heartbeat responses is future work.

## Auth-related deployment settings

- Client requests must be authenticated by the external service described in [security.md](security.md). The API expects `X-User-Email` on every client route.
- Device routes require `Authorization: Bearer <DEVICE_API_TOKEN>`.
- `DOMAIN` is used to construct the client and device API hostnames. The actual TLS termination, reverse proxy routing, and header injection are deployment responsibilities described in [deployment.md](../operations/deployment.md).
