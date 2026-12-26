# open-iot documentation

This directory is the documentation map for open-iot. It is written for both people and agents: start here, then open only the files relevant to the task.

All repository documentation, comments, and identifiers are in English.

## Project structure

```mermaid
---
config:
  treeView:
    showIcons: true
    defaultIconPack: material-icon-theme
    filenameIcons:
      Dockerfile: docker
      LICENSE: license
    extensionIcons:
      .css: css
      .html: html
      .js: javascript
      .json: json
      .md: markdown
      .sql: database
      .svelte: svelte
      .toml: toml
      .ts: typescript
      .yaml: yaml
      .yml: yaml
---
treeView-beta
    .config/
        docker/ ## container configuration
        k8s/ ## Kubernetes configuration
        nginx/ ## reverse proxy configuration
        postgres/
            init.sql ## PostgreSQL schema and functions
        sqlite/
            init.sql ## SQLite schema
    .github/
        workflows/ ## CI workflows
    app/ ## unified Tauri Node application
        src/ ## SvelteKit frontend source
            app.css
            app.d.ts
            app.html
            lib/
                Header.svelte
                Icon.svelte
                Toast.svelte
                api.ts
                index.ts
                stores.ts
                modals/
                    Account.svelte
                    Switch.svelte
            routes/
                +layout.svelte
                +page.svelte
        src-tauri/ ## Rust backend and Tauri configuration
        static/
        package.json
        svelte.config.js
        tsconfig.json
        vite.config.js
    firmware/ ## device firmware, one directory per kind
    docs/ ## this documentation
    AGENTS.md
    LICENSE
    README.md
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
    defaultIconPack: material-icon-theme
    extensionIcons:
      .md: markdown
---
treeView-beta
    docs/
        "<a href='README.md'>README.md</a>" :::highlight ## this map, core terms, documentation rules
        "<a href='architecture/README.md'>architecture</a>/"
            "<a href='architecture/README.md'>README.md</a>" ## overview and component diagram [agreed]
            "<a href='architecture/system.md'>system.md</a>" ## actors, MVP, ports, data flow [agreed]
            "<a href='architecture/state-and-status.md'>state-and-status.md</a>" ## state, telemetry timing, status colors [agreed]
            "<a href='architecture/security.md'>security.md</a>" ## trust boundaries and queued encryption [agreed]
            "<a href='architecture/configuration.md'>configuration.md</a>" ## Node and device settings [agreed]
            "<a href='architecture/roadmap.md'>roadmap.md</a>" ## queued features and ideas [living]
        "<a href='decisions/README.md'>decisions</a>/"
            "<a href='decisions/README.md'>README.md</a>" ## ADR rules, index, template [living]
            "<a href='decisions/0001-factory-assigned-device-id.md'>0001-factory-assigned-device-id.md</a>"
            "<a href='decisions/0002-shared-device-api-token.md'>0002-shared-device-api-token.md</a>"
            "<a href='decisions/0003-device-certificates-and-public-keys.md'>0003-device-certificates-and-public-keys.md</a>"
            "<a href='decisions/0004-ephemeral-presence.md'>0004-ephemeral-presence.md</a>"
            "<a href='decisions/0005-device-hello-telemetry-endpoints.md'>0005-device-hello-telemetry-endpoints.md</a>"
            "<a href='decisions/0006-postgresql-functions-for-api-operations.md'>0006-postgresql-functions-for-api-operations.md</a>"
            "<a href='decisions/0007-unified-tauri-node.md'>0007-unified-tauri-node.md</a>"
            "<a href='decisions/0008-mvp-plain-http-no-auth.md'>0008-mvp-plain-http-no-auth.md</a>"
            "<a href='decisions/0009-sqlite-default-postgres-optional.md'>0009-sqlite-default-postgres-optional.md</a>"
            "<a href='decisions/0010-device-clock-ids-payload-flattening.md'>0010-device-clock-ids-payload-flattening.md</a>"
            "<a href='decisions/0011-primary-node-nvs.md'>0011-primary-node-nvs.md</a>"
            "<a href='decisions/0012-device-http-transport-and-kconfig.md'>0012-device-http-transport-and-kconfig.md</a>"
        "<a href='database/README.md'>database</a>/"
            "<a href='database/README.md'>README.md</a>" ## SQLite/Postgres conventions, ER diagram [agreed]
            "<a href='database/nodes.md'>nodes.md</a>" ## known Nodes and local Node identity [agreed]
            "<a href='database/devices.md'>devices.md</a>" ## device identity, primary Node, metadata [agreed]
            "<a href='database/telemetry.md'>telemetry.md</a>" ## payload records, timestamps, PK [agreed]
            "<a href='database/scenarios.md'>scenarios.md</a>" ## inactive scenarios table [placeholder]
        "<a href='api/README.md'>api</a>/"
            "<a href='api/README.md'>README.md</a>" ## surfaces, ports, conventions [agreed]
            "<a href='api/node-http.md'>node-http.md</a>" ## Node HTTP on 4545: /, /api, /health [agreed]
            "<a href='api/device-to-node.md'>device-to-node.md</a>" ## hello, telemetry packet, Node network [agreed]
            "<a href='api/client-to-device.md'>client-to-device.md</a>" ## device /health on 80 and port 54545 [agreed]
        "<a href='device-kinds/README.md'>device-kinds</a>/"
            "<a href='device-kinds/README.md'>README.md</a>" ## how to describe a device kind [agreed]
            "<a href='device-kinds/thermometer_indoor.md'>thermometer_indoor.md</a>" ## SHT40 + ESP32-C3 [draft]
            "<a href='device-kinds/thermometer_outdoor.md'>thermometer_outdoor.md</a>" ## DS18B20 + ESP32-C3, MVP path [agreed]
        "<a href='frontend/README.md'>frontend</a>/"
            "<a href='frontend/README.md'>README.md</a>" ## SPA behavior, statuses, refresh [living]
        "<a href='operations/deployment.md'>operations</a>/"
            "<a href='operations/deployment.md'>deployment.md</a>" ## Node modes, ports, storage, network [agreed]
```

`Agreed` means the current model is decided. `Draft` means direction is known but details are still open. `Placeholder` means the schema is reserved without active behavior. `Living` files are updated as implementation changes.

Diagram notes:

- `treeView` link syntax is an inline link inside a quoted label, for example `"<a href='path.md'>name.md</a>"`. Inline links are enabled by default in Mermaid v13 labels. The optional `target` attribute accepts `_self`, `_blank`, `_parent`, or `_top` (default `_blank`), and `title` adds a tooltip. treeView has no `click` directive.
- Icon packs are Iconify JSON collections, not part of Mermaid. Mermaid bundles only the built-in `file` and `folder` glyphs; other icons need `@mermaid-js/plugin-icons` and `registerIconPacks` in the page or renderer that draws the diagram. Packs are available from https://icon-sets.iconify.design/material-icon-theme/ or the npm package `@iconify-json/material-icon-theme`. An unregistered icon renders as `?`.
- GitHub does not run custom Mermaid plugin registration and does not bundle Iconify packs, so on GitHub use the built-in icons (remove `defaultIconPack`, `filenameIcons`, and `extensionIcons`) or put emoji in labels. The `treeView` keyword requires Mermaid v13; older versions use `treeView-beta`.
- Extension icon maps match plain file labels only. Linked labels contain link markup, so linked files fall back to the built-in `file` icon. Add `icon(material-icon-theme:markdown)` to a linked node only when its type icon is required.
- Other treeView features available when useful: `:::highlight` and custom `:::class`, `##` descriptions, quoted labels, box-drawing input, `%%` comments, `icon(none)` to hide one icon, and config or theme variables such as `rowIndent`, `paddingX`, `paddingY`, `lineThickness`, `labelFontSize`, `labelColor`, `dirLabelColor`, `lineColor`, `iconColor`, `descriptionColor`, `highlightBg`, and `highlightStroke`.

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
