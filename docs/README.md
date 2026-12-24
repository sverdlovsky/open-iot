# open-iot documentation

This directory is the documentation map for open-iot. It is written for both people and agents: start here, then open only the files relevant to the task.

All repository documentation, comments, and identifiers are in English.

## Project structure

```text
open-iot/
├── .config/
│   ├── docker/                 # container configuration
│   ├── k8s/                    # Kubernetes configuration
│   ├── nginx/                  # reverse proxy configuration
│   └── postgres/init.sql       # reference PostgreSQL schema
├── .github/workflows/          # CI workflows
├── api/                        # Rust backend, to be merged into Tauri
├── firmware/                   # device firmware, one directory per kind
├── web/                        # SvelteKit single-page frontend
│   ├── src/
│   │   ├── app.css
│   │   ├── app.d.ts
│   │   ├── app.html
│   │   ├── lib/
│   │   │   ├── Header.svelte
│   │   │   ├── Icon.svelte
│   │   │   ├── Toast.svelte
│   │   │   ├── index.ts
│   │   │   ├── stores.ts
│   │   │   └── modals/
│   │   │       ├── Account.svelte
│   │   │       └── Switch.svelte
│   │   └── routes/
│   │       ├── +layout.svelte
│   │       └── +page.svelte
│   ├── static/
│   ├── Dockerfile
│   ├── nginx.conf
│   ├── package.json
│   ├── svelte.config.js
│   ├── tsconfig.json
│   └── vite.config.ts
├── docs/                       # this documentation
├── AGENTS.md
├── LICENSE
└── README.md
```

Notes about the current tree:

- The frontend has a visual-only implementation. Element layout and styling are usable as a UI reference, but scripts, requests, logic, and the types in `web/src/lib/stores.ts` are not final contracts. Do not document or preserve them as behavior unless the task explicitly implements them.
- `api/` and `web/` are expected to be merged into a Tauri application. Project structure is not changed until that merge.
- `.config/postgres/init.sql` is the reference PostgreSQL schema; SQLite is the default local database and uses equivalent tables.

## Documentation map

Paths are relative to `docs/`. Status is shown in brackets.

```text
docs/
├── README.md                         # this map, core terms, documentation rules
├── architecture/
│   ├── README.md                     # overview and component diagram [agreed]
│   ├── system.md                     # actors, MVP, ports, data flow [agreed]
│   ├── state-and-status.md           # state, telemetry timing, status colors [agreed]
│   ├── security.md                   # trust boundaries and queued encryption [agreed]
│   ├── configuration.md              # Node and device settings [agreed]
│   └── roadmap.md                    # queued features and ideas [living]
├── decisions/
│   ├── README.md                     # ADR rules, index, template [living]
│   ├── 0001-factory-assigned-device-id.md
│   ├── 0002-shared-device-api-token.md
│   ├── 0003-device-certificates-and-public-keys.md
│   ├── 0004-ephemeral-presence.md
│   ├── 0005-device-hello-telemetry-endpoints.md
│   ├── 0006-postgresql-functions-for-api-operations.md
│   ├── 0007-unified-tauri-node.md
│   ├── 0008-mvp-plain-http-no-auth.md
│   ├── 0009-sqlite-default-postgres-optional.md
│   ├── 0010-device-clock-ids-payload-flattening.md
│   ├── 0011-primary-node-nvs.md
│   └── 0012-device-http-transport-and-kconfig.md
├── database/
│   ├── README.md                     # SQLite/Postgres conventions, ER diagram [agreed]
│   ├── nodes.md                      # known Nodes and local Node identity [agreed]
│   ├── devices.md                    # device identity, primary Node, state mirror [agreed]
│   ├── telemetry.md                  # payload flattening, timestamps, PK [agreed]
│   └── scenarios.md                  # inactive scenarios table [placeholder]
├── api/
│   ├── README.md                     # surfaces, ports, conventions [agreed]
│   ├── node-http.md                  # Node HTTP on 4545: /, /api, /health [agreed]
│   ├── device-to-node.md             # hello, telemetry packet, Node network [agreed]
│   └── client-to-device.md           # device /health on 80 and port 54545 [agreed]
├── device-kinds/
│   ├── README.md                     # how to describe a device kind [agreed]
│   ├── thermometer_indoor.md         # SHT40 + ESP32-C3 [draft]
│   └── thermometer_outdoor.md        # DS18B20 + ESP32-C3, MVP path [agreed]
├── frontend/
│   └── README.md                     # SPA behavior, statuses, refresh [living]
└── operations/
    └── deployment.md                 # Node modes, ports, storage, network [agreed]
```

`Agreed` means the current model is decided. `Draft` means direction is known but details are still open. `Placeholder` means the schema is reserved without active behavior. `Living` files are updated as implementation changes.

## Core terms

- **Node**: one instance of the unified Tauri application. It always runs the backend, stores local data, and either shows the SPA in a desktop window or serves it with `--server` on port `4545`.
- **Web client**: the SvelteKit SPA shown in the Tauri window or in a browser served by a Node.
- **Device**: an ESP32-C3 IoT device such as `thermometer_indoor` or `thermometer_outdoor`.
- **Primary Node**: the Node a device contacts for `hello` and telemetry. Stored in device NVS with a compiled fallback.
- **Kind**: free-form device type string selecting firmware behavior, telemetry interpretation, and UI modal.
- **Hello**: first device request on boot; registers/updates the device, synchronizes time, receives telemetry id offset, and later encryption key/node list.
- **Telemetry**: measurement dictionaries stored by a Node. The outer packet has `id`, `payload`, and `cat`.
- **Payload**: the packet field containing a dictionary or nested lists of dictionaries that flatten into telemetry records.
- **Queue**: device-side RAM list of unsent telemetry packets, cleared on `200`.
- **State**: device control parameters stored in device NVS and mirrored in the Node database as `Devices.state`. Actual state remains on the device.
- **Health**: `GET /health` returning `200`; on devices port `80`, on Nodes port `4545`.
- **Sync group**: future replacement for accounts; synchronized Nodes share all devices of each other.

Terminology rules:

- Use **Node** for the unified application instance, **web client** for the SPA, and **device** for hardware.
- Use **MVP** for the current implementation scope; other work is a queued feature in the roadmap.
- There is no separate central server, account, owner, or server password in the current model.
- Use **telemetry** for measurement dictionaries; use **payload** for the packet field.
- Use **cat** for the time column name: creation time in entity tables and device Unix-seconds timestamp in telemetry.

## Where to add new information

Use the first matching row. If no file exists yet, create it in the listed location, add it to the documentation map, and keep it focused.

| Kind of information | Where it belongs |
| --- | --- |
| High-level architecture overview and diagrams | `architecture/README.md`; details in `architecture/system.md` |
| Device state, telemetry timing, health, status colors, refresh | `architecture/state-and-status.md` |
| Trust boundaries, encryption queue, network exposure | `architecture/security.md` |
| Environment variables, firmware settings, ports | `architecture/configuration.md` |
| Queued work, future designs, uncommitted ideas | `architecture/roadmap.md` |
| A chosen approach with tradeoffs, especially a provisional one | New numbered ADR in `decisions/` and update `decisions/README.md` |
| Tables, columns, constraints, indexes, schema invariants | `database/README.md` and the relevant table file in `database/` |
| An endpoint, port, or protocol change | The relevant file in `api/` and the catalog in `api/README.md` |
| A device kind's hardware, state, telemetry, firmware path, UI modal | `device-kinds/<kind>.md` and `device-kinds/README.md` |
| Frontend behavior, rendering, refresh rules | `frontend/README.md`; split into subfiles if it grows |
| Deployment topology, ports, storage, proxies | `operations/deployment.md` |
| Shared terminology | This file |

## Documentation update rules

1. **Update docs in the same change as the behavior.** A code change that alters an endpoint, schema, setting, MVP scope, or data flow is incomplete until affected docs are updated.
2. **Put each fact in one place.** Other files link to it instead of copying it. If a fact spans topics, keep the full explanation in the owning file and summarize only what is needed elsewhere.
3. **Prefer extending an existing file.** Split a file only when it covers multiple independent topics or becomes hard to scan. When creating or moving files, update the map above and fix inbound links.
4. **Record choices, not only descriptions.** Resolved architecture questions and deliberate provisional choices go into an ADR. Mark temporary decisions as provisional and explain the limitation.
5. **Do not lose queued ideas.** If work reveals a useful feature, edge case, or deferred design that is not part of MVP, add it to `architecture/roadmap.md`.
6. **Keep MVP boundaries explicit.** Do not describe queued synchronization, encryption, scenarios, UDP, broadcasts, or firmware update as if they already exist.
7. **Document contracts, not unfinished implementation.** Do not copy placeholder types or demo requests from `web/` or unfinished code from `api/` into the docs.
8. **Keep entries compact and concrete.** Use tables for settings and catalogs, short examples for payloads, and links to the owning document instead of repeating background.
9. **Close the loop before finishing a task.** Check the map, update relevant files, mark drafts as agreed when finalized, and remove contradictions or stale notes.

Minimum completion checklist for any component change:

- Identify every map row affected by the change.
- Update the owning file and any catalog or index that links to it.
- Add an ADR if the change resolves an architectural choice or introduces a provisional tradeoff.
- Add anything queued to the roadmap.
- Verify that examples, field names, ports, setting names, and status colors match across all touched files.
