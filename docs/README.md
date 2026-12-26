# open-iot documentation

This directory is the documentation map for open-iot. It is written for both people and agents: start here, then open only the files relevant to the task.

All repository documentation, comments, and identifiers are in English.

## Project structure

```mermaid
---
config:
  treeView:
    showIcons: true
---
treeView-beta
    .config/
        docker/ ## container configuration
        k8s/ ## Kubernetes configuration
        nginx/ ## reverse proxy configuration
        postgres/
            init.sql icon(logos:sql) ## PostgreSQL schema and functions
        sqlite/
            init.sql icon(logos:sql) ## SQLite schema
    .github/
        workflows/ ## CI workflows
    app/ ## unified Tauri Node application
        src/ ## SvelteKit frontend source
            app.css icon(logos:css)
            app.d.ts icon(logos:typescript)
            app.html icon(logos:html)
            lib/
                Header.svelte icon(logos:svelte)
                Icon.svelte icon(logos:svelte)
                Toast.svelte icon(logos:svelte)
                api.ts icon(logos:typescript)
                index.ts icon(logos:typescript)
                stores.ts icon(logos:typescript)
                modals/
                    Account.svelte icon(logos:svelte)
                    Switch.svelte icon(logos:svelte)
            routes/
                +layout.svelte icon(logos:svelte)
                +page.svelte icon(logos:svelte)
        src-tauri/ ## Rust backend and Tauri configuration
        static/
        package.json icon(logos:json)
        svelte.config.js icon(logos:javascript)
        tsconfig.json icon(logos:json)
        vite.config.js icon(logos:javascript)
    firmware/ ## device firmware, one directory per kind
    docs/ ## this documentation
    AGENTS.md icon(logos:markdown)
    LICENSE
    README.md icon(logos:markdown)
```

Notes about the current tree:

- Device cards in the frontend still use a visual demo array. The weather widget reads indoor and outdoor temperatures from the Node database through the local API.
- `app/` is the unified Tauri application; the Rust backend and SvelteKit frontend live in one project.
- `.config/postgres/init.sql` and `.config/sqlite/init.sql` define engine-specific schemas; each engine uses its own queries in the storage layer.

## Documentation map

Paths are relative to `docs/`. Status is shown in brackets.

```mermaid
---
config:
  treeView:
    showIcons: true
---
treeView-beta
    docs/
        README.md :::highlight icon(logos:markdown) ## this map, core terms, documentation rules
        architecture/
            README.md icon(logos:markdown) ## overview and component diagram [agreed]
            system.md icon(logos:markdown) ## actors, MVP, ports, data flow [agreed]
            state-and-status.md icon(logos:markdown) ## state, telemetry timing, status colors [agreed]
            security.md icon(logos:markdown) ## trust boundaries and queued encryption [agreed]
            configuration.md icon(logos:markdown) ## Node and device settings [agreed]
            roadmap.md icon(logos:markdown) ## queued features and ideas [living]
        decisions/
            README.md icon(logos:markdown) ## ADR rules, index, template [living]
            0001-factory-assigned-device-id.md icon(logos:markdown)
            0002-shared-device-api-token.md icon(logos:markdown)
            0003-device-certificates-and-public-keys.md icon(logos:markdown)
            0004-ephemeral-presence.md icon(logos:markdown)
            0005-device-hello-telemetry-endpoints.md icon(logos:markdown)
            0006-postgresql-functions-for-api-operations.md icon(logos:markdown)
            0007-unified-tauri-node.md icon(logos:markdown)
            0008-mvp-plain-http-no-auth.md icon(logos:markdown)
            0009-sqlite-default-postgres-optional.md icon(logos:markdown)
            0010-device-clock-ids-payload-flattening.md icon(logos:markdown)
            0011-primary-node-nvs.md icon(logos:markdown)
            0012-device-http-transport-and-kconfig.md icon(logos:markdown)
        database/
            README.md icon(logos:markdown) ## SQLite/Postgres conventions, ER diagram [agreed]
            nodes.md icon(logos:markdown) ## known Nodes and local Node identity [agreed]
            devices.md icon(logos:markdown) ## device identity, primary Node, metadata [agreed]
            telemetry.md icon(logos:markdown) ## payload records, timestamps, PK [agreed]
            scenarios.md icon(logos:markdown) ## inactive scenarios table [placeholder]
        api/
            README.md icon(logos:markdown) ## surfaces, ports, conventions [agreed]
            node-http.md icon(logos:markdown) ## Node HTTP on 4545: /, /api, /health [agreed]
            device-to-node.md icon(logos:markdown) ## hello, telemetry packet, Node network [agreed]
            client-to-device.md icon(logos:markdown) ## device /health on 80 and port 54545 [agreed]
        device-kinds/
            README.md icon(logos:markdown) ## how to describe a device kind [agreed]
            thermometer_indoor.md icon(logos:markdown) ## SHT40 + ESP32-C3 [draft]
            thermometer_outdoor.md icon(logos:markdown) ## DS18B20 + ESP32-C3, MVP path [agreed]
        frontend/
            README.md icon(logos:markdown) ## SPA behavior, statuses, refresh [living]
        operations/
            deployment.md icon(logos:markdown) ## Node modes, ports, storage, network [agreed]
```

`Agreed` means the current model is decided. `Draft` means direction is known but details are still open. `Placeholder` means the schema is reserved without active behavior. `Living` files are updated as implementation changes.

## Core terms

- **Node**: one instance of the unified Tauri application. It always runs the backend, stores local data, and either shows the SPA in a desktop window or serves it with `--server` on port `4545`.
- **Web client**: the SvelteKit SPA shown in the Tauri window or in a browser served by a Node.
- **Device**: an ESP32-C3 IoT device such as `thermometer_indoor` or `thermometer_outdoor`.
- **Primary Node**: the Node a device contacts for `hello` and telemetry. Stored in device NVS with a compiled fallback.
- **Kind**: free-form device type string selecting firmware behavior, telemetry interpretation, and UI modal.
- **Hello**: first device request on boot; registers/updates the device, synchronizes time, and later receives encryption key/node list.
- **Telemetry**: measurement dictionaries stored by a Node. The outer packet has `id`, `payload`, and `cat`.
- **Payload**: the packet field containing a measurement dictionary stored as one telemetry record.
- **Queue**: device-side RAM list of unsent telemetry packets, cleared on `200`.
- **State**: device metadata stored in the Node database (`ip`, `name`, `kind`, `room`), updated by `hello`; there is no `Devices.state` column.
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
