# Queued features and roadmap

This file collects features that are queued after the MVP and ideas that should not be lost. Nothing here is implemented unless another document says so. The MVP is defined by the outdoor thermometer path in [system.md](system.md).

## Next: group-key encryption

Encryption is the next feature after basic device-Node communication works. It is not part of MVP.

- The first Node generates a symmetric group key and distributes it to all devices.
- Synchronization creates a new key and applies it everywhere.
- Any change to the list of Nodes also rotates the key.
- Old keys are retained by Nodes and devices so a device that was offline during key distribution can synchronize later.
- All requests on ports `45454` and `54545` require encryption with the group key: synchronization, parameter updates, state changes, hello/telemetry, and broadcast requests.
- Requests that cannot be decrypted are ignored.
- Port `4545` (HTTP web/API) and device `/health` on port `80` are outside the group-key encryption scheme. If HTTPS is needed for the web surface, use an external reverse proxy.
- ESP32 encryption uses Mbed TLS.

## Synchronization and sync groups

Accounts are postponed indefinitely; synchronization groups replace them.

- Synchronized Nodes form a group and all Nodes in the group get access to all devices of the other Nodes. There are no per-user roles in this model.
- Nodes share their device lists with each other. Node list and Node information live in the `Nodes` table.
- Data duplication between applications is planned; the telemetry primary key `cat` prevents duplicates, and conflicts are not expected.
- Nodes can be added/removed from the group; these events rotate the encryption key as described above.
- A Node knows its own devices and shares them with the group. Devices learn the list of Nodes from the `hello` response in the future so they can switch to another Node if their primary Node is unavailable.
- Devices can be reassigned to another Node remotely (for example from a permanent Node to a temporary one). The NVS primary Node value takes precedence over the compiled fallback for this purpose.
- Broadcast discovery: devices can broadcast to `45454` to find nearby clients/Nodes, and synchronized clients can broadcast to `54545` to find active devices. Any participant may initiate broadcasts; Nodes and devices decide individually whether to answer.
- The device `hello` and `telemetry` HTTP paths on `45454` are defined; exact synchronization and broadcast message formats on `45454` and `54545` are still open.

## Remote control for NATed devices

Devices behind NAT cannot accept direct requests on `54545`. Management through responses to telemetry submissions remains planned:

- A device's telemetry submission may receive a non-empty response containing control parameters when the Node has pending changes.
- The device applies those parameters when it receives them; this is the remote path for blue-status devices.
- The existing queue/retry flow remains: a `200` response clears telemetry, while control responses need their own semantics once designed.
- This path must be covered by group-key encryption.

## Transport and network

- UDP support is queued. `USE_UDP=false` means TCP for MVP; setting `USE_UDP=true` must fail fast/panic until UDP is implemented.
- IPv6 support was considered earlier as an IPv6-only design and set aside because IPv6 availability is limited and security implications were undesirable. It remains an optional future addition.
- Broadcast-based discovery on ports `45454` and `54545` is queued along with synchronization.

## Firmware and devices

- Firmware update through the app is an idea: the Node flashes a device and automatically transfers all parameters after flashing.
- Mbed TLS integration on ESP32 is part of the encryption feature.
- The indoor thermometer kind `thermometer_indoor` (SHT40, ESP32-C3) is documented; the outdoor kind `thermometer_outdoor` (DS18B20, ESP32-C3) is the MVP completion path.
- Device deletion and reassignment between Nodes are not exposed yet.
- Device-provided capabilities for dynamic UI and validation are an idea; `kind` remains free-form for now.
- More dedicated kind modals can be added; unknown kinds use the generic switch modal.

## Scenarios

Scenarios are not part of MVP; the `Scenarios` table and visual list are placeholders.

- Triggers and actions are not modeled.
- Execution location is undecided, especially for NATed devices.
- Node/group and device links for scenarios are future work.

## Telemetry, charts, and retention

- Telemetry validation is deferred until charts exist; parsing depends on kind and chart type.
- Charts are planned per device.
- Telemetry is not partitioned and has no retention policy yet.
- Telemetry stores arbitrary dictionary payloads with device timestamps.
- Telemetry payload dictionaries are stored as one row keyed by `cat`; there is no payload flattening.

## Frontend and experience

- The SPA is shared between desktop Tauri mode and server mode. The web refresh timer defaults to one minute and runs only while a page is open.
- A separate external weather/forecast provider for the widget is not defined.
- The scenarios UI remains non-functional until the scenario model exists.
- Accounts and login UI are removed from the current model; sync groups are the future access model. Other authentication methods are not planned in the near term.

## Application structure

- `api/` and `web/` will be merged into the Tauri application. The project structure is not changed until that merge.
- Each device kind has firmware under `firmware/`; ESP-IDF is the expected framework.
- Multiple Nodes operate independently; synchronization is the way they exchange data. There is no separate server process mode beyond `--server` hiding the UI.
