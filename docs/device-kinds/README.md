# Device kinds

## Rules

- `kind` is a free-form string declared by a device and stored by the server. The server does not enforce an allowlist.
- A kind-specific document defines:
  - the `state` dictionary: keys, value types, defaults, and update semantics;
  - the `telemetry` dictionary: measurement keys and units;
  - kind-specific behavior for `GET /v1/snapshot` and `PATCH /v1/state`;
  - the frontend modal and control behavior for that kind.
- All kinds use the same common direct endpoints and response envelope documented in [client-to-device.md](../api/client-to-device.md).
- Kinds without a dedicated frontend modal use the generic `Switch.svelte` modal, which shows the name and a power toggle.
- The frontend obtains state and telemetry directly from the device. The server only stores kind strings and telemetry packets.

## Kinds

| Kind | Status | Document |
| --- | --- | --- |
| `thermometer` | First Stage 1 kind | [thermometer.md](thermometer.md) |

## Adding a kind

1. Create `docs/device-kinds/<kind>.md` with state and telemetry schemas and modal behavior.
2. Add it to the table above.
3. Update the frontend documentation if a new modal is added.
4. Keep server changes minimal unless capability validation is introduced later.
