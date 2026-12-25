# Device kinds

## Rules

- `kind` is a free-form string declared by a device in `hello` and stored by the Node. The Node does not enforce an allowlist.
- Each kind document defines:
  - the hardware and firmware location under `firmware/<kind>/`;
  - the telemetry dictionary: measurement keys and units;
  - the device state, meaning metadata stored in the Node database and configuration stored in NVS;
  - the frontend presentation/modal and any dedicated device behavior.
- Firmware uses ESP-IDF unless a kind document says otherwise. Mbed TLS is planned for the queued encryption feature.
- All kinds use the shared device-to-Node protocol on `45454` and expose `/health` on port `80` plus direct traffic on `54545`.
- Kinds without a dedicated frontend modal use the generic `Switch.svelte` modal.
- The web client displays device metadata and telemetry from the Node database. It does not obtain state directly from the device.

## Kinds

| Kind | Hardware | Status | Document |
| --- | --- | --- | --- |
| `thermometer_indoor` | ESP32-C3 + SHT40 | Documented; extends the weather widget | [thermometer_indoor.md](thermometer_indoor.md) |
| `thermometer_outdoor` | ESP32-C3 + DS18B20 | MVP completion path | [thermometer_outdoor.md](thermometer_outdoor.md) |

## Firmware layout

```text
firmware/
├── thermometer_indoor/    # kind thermometer_indoor
└── thermometer_outdoor/   # kind thermometer_outdoor
```

Each directory contains the firmware for one device kind. The directory itself may contain build configuration and ESP-IDF project files.

## Adding a kind

1. Create `docs/device-kinds/<kind>.md` with hardware, telemetry, state, and UI behavior.
2. Add it to the table above and create `firmware/<kind>/`.
3. Update the frontend documentation if a new modal is added.
4. Keep Node changes minimal unless capability validation is introduced later.
