# Frontend

The frontend is a SvelteKit single-page application under `app/src/`. The same SPA is rendered inside the Tauri desktop window and will be served by a Node in server mode over HTTP on port `4545`. The visual implementation is ahead of backend integration; device cards currently use a demo array, and the types in `app/src/lib/stores.ts` are not contracts.

## Layout

- The main page is a dashboard with a device list, a weather/temperature widget, and a scenarios list placeholder.
- The header contains room filters, a clock, and a notifications/account area from the old visual design. Accounts and login were removed from the architecture; the account UI is obsolete unless repurposed.
- Device cards support a primary action such as a power toggle and a secondary action (long press or right click) that opens a modal for the device.
- The modal is selected by device `kind`. Kinds without a dedicated modal use the generic switch modal (`Switch.svelte`) showing the device name and a power control.
- The scenarios section and report cards are visual-only placeholders until their features exist.

## Data flow

1. The web client calls the Node API on loopback `http://127.0.0.1:4545/api/devices` in desktop mode. Device metadata and stored telemetry are read from the Node database.
2. For each device it calls `GET http://{device.ip}/health` on port `80` to check whether the device is directly reachable. This is the only device response the web client reads outside the Node database.
3. The weather widget displays indoor and outdoor temperatures from stored telemetry in the database. The Node returns the latest `payload.t` for devices with `kind = 'thermometer_indoor'` and `kind = 'thermometer_outdoor'`; missing values render as `--`.
4. Device metadata (`ip`, `name`, `kind`, `room`) is read from the Node database, not directly from the device.
5. Device cards and scenarios currently use visual demo data; device state updates are not wired to the database yet.

Concrete `/api/...` paths and direct device request shapes are still being finalized in the Node HTTP and device APIs.

## Status colors

Status colors combine database telemetry time with the direct `/health` result. Precedence is documented in [state-and-status.md](../architecture/state-and-status.md):

- red: `/health` fails and no recent telemetry exists within timeout;
- blue: `/health` fails but the device's latest telemetry is within timeout (typically NAT/unreachable directly);
- gray: `/health` succeeds and the device state is off;
- green: `/health` succeeds and the device state is on.

The latest telemetry time (`last_seen`) is derived from the latest `Telemetry.cat` and helps estimate when the device last reached its Node.

## Refresh

- The web page owns the refresh loop. On load and on timer ticks it fetches data from the Node API; device `/health` checks are still being integrated.
- `REFRESH_INTERVAL_SECONDS` defaults to `60` and is configurable as a setting.
- Because refresh is initiated by the web page, a Node with no open page does not poll devices or hit the database in the background.
- Two clients updating state concurrently both receive success; last write wins.
- Other clients see updates on their next refresh.

## Authentication

MVP has no accounts, login, JWT, or server password. Any user who can open the Node page on port `4545` can interact with it. HTTPS or access restriction can be added by placing port `4545` behind nginx or another reverse proxy.

## Weather widget

- The top value comes from the latest telemetry of `thermometer_indoor` using payload key `t`.
- The bottom value comes from the latest telemetry of `thermometer_outdoor` using payload key `t`.
- If no matching telemetry exists, the widget displays `--`.
- An external weather/forecast provider is not defined; see the roadmap.

## Scenarios

The scenario list is visual only; scenarios are not part of MVP and have no working backend contract.

## Direct device traffic

- Device `/health` is called on port `80`.
- Direct device interactions and future broadcast discovery use port `54545`. Exact request paths and payloads are still being designed.
- MVP uses plain HTTP with no certificates or tokens; group-key encryption on `54545` is the next queued feature.

## Updating this document

Document implemented behavior here, not placeholder logic from `app/src/lib/stores.ts`. When a kind gets a dedicated modal, add its behavior to the kind document and summarize the difference here.
