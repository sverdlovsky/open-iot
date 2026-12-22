# Frontend

The frontend is a SvelteKit single-page application under `web/`. The visual layout is ahead of backend integration. Do not treat current scripts, demo data, fetch examples, or the types in `web/src/lib/stores.ts` as contracts.

## Layout

- The main page is a dashboard with a device list, a weather/temperature widget, and a scenarios list.
- The header contains room filters, a clock, notifications, and an account/login area that works with the external auth service.
- Device cards support a primary action (quick power toggle by tapping) and a secondary action (long press or right click) that opens a modal for that device.
- The modal is selected by device `kind`. Kinds without a dedicated modal use the generic switch modal (`Switch.svelte`), showing the device name and a power control.
- The scenarios section and report cards are visual-only placeholders until their backend features exist.

## Data flow

1. The client obtains the list of accessible devices from `GET https://api.${DOMAIN}/v1/devices`. The response contains metadata only: id, IP, public key, name, kind, room, last-seen time, and online flag.
2. The client probes each device directly with `GET /v1/snapshot` using the device IP, HTTPS port, and public key. Readings are taken by the device at request time.
3. The response provides `state` and `telemetry`. The frontend interprets them according to `kind`.
4. State changes from the UI are sent directly to the device with `PATCH /v1/state`, not to the server. The server does not store state or current telemetry.
5. The weather widget displays readings from the indoor and outdoor thermometers together. Both devices use the `thermometer` kind. The visualization should show both values in one widget.

The frontend never receives device state or current telemetry from the server.

## Status colors

Status colors are derived on the frontend from server metadata plus direct probe results. Precise precedence is in [state-and-presence.md](../architecture/state-and-presence.md):

- red: server reports the device offline / stale heartbeat;
- blue: server reports the device online, but the direct probe failed;
- gray: direct probe succeeded and the device state is off;
- green: direct probe succeeded and the device state is on.

A small gray `last_seen` text under the device helps estimate when the next heartbeat and potential server-delivered parameters may arrive. In Stage 1 blue means direct control is unavailable; remote control through heartbeat responses is future work.

## Refresh and concurrency

- Stage 1 refreshes through a manual page refresh.
- Automatic refresh roughly once per minute is planned for a later stage.
- Two clients updating state concurrently both receive `200`; last write wins.
- Other clients see a direct state change only after another snapshot/refresh.

## Authentication

Login and account screens are provided through the external auth service, not the server API. The server API expects `X-User-Email` to be injected by the upstream service. There is no frontend-side JWT validation contract in this repository.

## Weather widget

The widget shows indoor and outdoor thermometer data obtained via direct snapshots from the two thermometer devices. Any additional external forecast provider is not defined yet; see the roadmap.

## Scenarios

The scenario list is present visually, but scenarios are outside Stage 1 and have no working backend contract.

## Updating this document

Document implemented behavior here, not placeholder logic from `web/src/lib/stores.ts`. When a kind gets a dedicated modal, add its behavior to the kind document and summarize the difference here.
