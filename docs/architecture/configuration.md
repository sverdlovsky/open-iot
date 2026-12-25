# Configuration

All setting names are uppercase and are the canonical names used by code, documentation, and firmware.

## Node runtime and environment

| Setting | Type | Default | Meaning |
| --- | --- | --- | --- |
| `--server` | CLI flag | off | Start the Node without a UI window and serve the SPA over HTTP on port `4545`. Without it the desktop Tauri window is shown; the backend is always active. |
| `DATABASE_URL` | string | unset | PostgreSQL connection string. When unset, the Node uses local SQLite. |
| `LISTEN_IPV4` | boolean | `true` | Bind IPv4 listeners. |
| `LISTEN_IPV6` | boolean | `true` | Bind IPv6 listeners. Both listen flags disabled must fail at startup. |
| `DEVICE_OFFLINE_TIMEOUT_SECONDS` | integer | `900` | Window after the latest telemetry timestamp during which a device is considered alive when `/health` fails (blue status). |
| `REFRESH_INTERVAL_SECONDS` | integer | `60` | Default web refresh interval. It is a user setting and runs from the web page, not from a Node background task. |
| `USE_UDP` | boolean | `false` | Transport selection. TCP is the only supported transport in MVP; setting this to `true` must fail fast/panic until UDP is implemented. |

Ports are fixed defaults in the current design:

| Name | Port | Used by |
| --- | --- | --- |
| `HTTP_PORT` | `4545` | Node HTTP frontend/API/health in server mode |
| `NODE_PORT` | `45454` | Node-to-Node and device-to-Node unicast/broadcast traffic |
| `DEVICE_PORT` | `54545` | Direct device traffic from clients/Nodes and discovery broadcasts |
| `DEVICE_HEALTH_PORT` | `80` | Device `/health` endpoint |

MVP does not use `DOMAIN`, server tokens, API subdomains, or Redis. Status is derived from the database telemetry timestamp and `/health`.

Node ids are persisted in the database. The local Node row is created on first initialization; its identifier format is internal and not configured by environment variables in MVP.

## Device firmware settings

Device firmware settings are Kconfig options changed with `idf.py menuconfig` under `Open-IoT device settings`.

| Setting | Type | Default | Meaning |
| --- | --- | --- | --- |
| `PRIMARY_NODE` | compile-time address | required per build | Address of the Node contacted for `hello` and telemetry. Copied to NVS on first boot only when NVS has no primary Node value; an existing NVS value wins. |
| `DEVICE_ID` | integer | required | Factory-assigned device id, stable across re-flashing. |
| `DEVICE_NAME` | string | required | Human-readable name sent in `hello`. |
| `DEVICE_KIND` | string | required | Kind, for example `thermometer_indoor` or `thermometer_outdoor`. |
| `DEVICE_ROOM` | string | optional | Room grouping label; sent as `null` when empty. |
| `WIFI_SSID` | string | required per build | Wi-Fi station network name. |
| `WIFI_PASSWORD` | string | optional | Wi-Fi station password; empty selects an open network. |
| `TELEMETRY_INTERVAL_SECONDS` | integer | `60` | Measurement and send-attempt timer. Every measurement creates a telemetry packet; there are no liveness-only requests. |
| `TELEMETRY_QUEUE_MAX_ITEMS` | integer | `60` | Maximum number of packets in the RAM queue. When full, the oldest packet is removed on each measurement before appending the new one. |
| `USE_UDP` | boolean | `false` | TCP is used by default. UDP is not implemented; `true` must fail fast/panic. |
| `DS18B20_GPIO` | integer | `4` | ESP32-C3 GPIO connected to the DS18B20 DATA pin for `thermometer_outdoor`; use an external 4.7 kOhm pull-up to 3.3 V. |

Device configuration parameters are stored in NVS. The telemetry retry queue is only in RAM and is cleared by a `200` response from the Node. Device time is synchronized from the Node during every `hello`; telemetry timestamps are Unix microseconds.

Device primary Node reset flow: flash a separate simple firmware that clears NVS, then flash the main firmware again so the compiled `PRIMARY_NODE` fallback is copied into NVS.

## Timing example

With defaults:

- a measurement and queue send attempt occurs every 60 seconds;
- the queue can hold up to 60 packets, dropping the oldest on overflow one per measurement;
- the weather page refreshes by default every 60 seconds while open;
- a device that fails `/health` stays blue while its latest telemetry is within 15 minutes.

## Related documents

- [system.md](system.md)
- [deployment.md](../operations/deployment.md)
- [device-kinds](../device-kinds/README.md)
