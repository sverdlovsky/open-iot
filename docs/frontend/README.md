# Frontend

The frontend is a SvelteKit single-page application under `web/`. The same SPA is rendered inside the Tauri desktop window and served by a Node in server mode over HTTP on port `4545`. The visual implementation is ahead of backend integration; do not treat current scripts, demo data, or the types in `web/src/lib/stores.ts` as contracts.

## Layout

- The main page is a dashboard with a device list, a weather/temperature widget, and a scenarios list placeholder.
- The header contains room filters, a clock, and a notifications/account area from the old visual design. Accounts and login were removed from the architecture; the account UI is obsolete unless repurposed.
- Device cards support a primary action such as a power toggle and a secondary action (long press or right click) that opens a modal for the device.
- The modal is selected by device `kind`. Kinds without a dedicated modal use the generic switch modal (`Switch.svelte`) showing the device name and a power control.
- The scenarios section and report cards are visual-only placeholders until their features exist.

## Data flow

1. The web client calls the Node API (`/api/...` on port `4545` in server mode). Device metadata, the state mirror, and stored telemetry are read from the Node database.
2. For each device it calls `GET http://{device.ip}/health` on port `80` to check whether the device is directly reachable. This is the only device response the web client reads outside the Node database.
3. The weather widget displays temperature from stored telemetry in the database. For the MVP completion path, the outdoor thermometer `thermometer_outdoor` sends temperature to the Node, the Node stores it in SQLite, and the widget displays that stored value.
4. State displayed by the web always comes from the Node database mirror (`Devices.state`), not directly from the device. The physical state remains independent and lives in device NVS.
5. When a user changes state from a UI element, the request goes to the Node API, which updates the database mirror and attempts to deliver the change to the device on port `54545` when reachable. The device may later report its actual state in `hello`.

The frontend does not receive state directly from devices. Concrete `/api/...` paths and direct device request shapes are to be finalized with the Node HTTP and device APIs.

## Status colors

Status colors combine database telemetry time with the direct `/health` result. Precedence is documented in [state-and-status.md](../architecture/state-and-status.md):

- red: `/health` fails and no recent telemetry exists within timeout;
- blue: `/health` fails but the device's latest telemetry is within timeout (typically NAT/unreachable directly);
- gray: `/health` succeeds and the state mirror reports off;
- green: `/health` succeeds and the state mirror reports on.

The latest telemetry time is a small gray text under the device and helps estimate when the device last reached its Node.

## Refresh

- The web page owns the refresh loop. On load and on timer ticks it fetches data from the Node API and checks each device `/health`.
- `REFRESH_INTERVAL_SECONDS` defaults to `60` and is configurable as a setting.
- Because refresh is initiated by the web page, a Node with no open page does not poll devices or hit the database in the background.
- Two clients updating state concurrently both receive success; last write wins.
- Other clients see updates on their next refresh.

## Authentication

MVP has no accounts, login, JWT, or server password. Any user who can open the Node page on port `4545` can interact with it. HTTPS or access restriction can be added by placing port `4545` behind nginx or another reverse proxy.

## Weather widget

- The MVP acceptance path uses the outdoor thermometer (`thermometer_outdoor`, DS18B20 + ESP32-C3) and reads its temperature from stored telemetry in the database.
- The indoor thermometer (`thermometer_indoor`, SHT40 + ESP32-C3) uses the same widget and database pipeline.
- An external weather/forecast provider is not defined; see the roadmap.

## Scenarios

The scenario list is visual only; scenarios are not part of MVP and have no working backend contract.

## Direct device traffic

- Device `/health` is called on port `80`.
- Direct device interactions, including state updates and future broadcast discovery, use port `54545`. Exact request paths and payloads are still being designed.
- MVP uses plain HTTP with no certificates or tokens; group-key encryption on `54545` is the next queued feature.

## Updating this document

Document implemented behavior here, not placeholder logic from `web/src/lib/stores.ts`. When a kind gets a dedicated modal, add its behavior to the kind document and summarize the difference here.
