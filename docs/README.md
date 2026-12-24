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
│   └── postgres/init.sql       # current database schema source
├── .github/workflows/          # CI workflows
├── api/                        # Rust (Axum) backend, work in progress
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
- `.config/postgres/init.sql` defines the current database schema.

## Documentation map

Paths are relative to `docs/`. Status is shown in brackets.

```text
docs/
├── README.md                         # this map, core terms, documentation rules
├── architecture/
│   ├── README.md                     # overview and component diagram [agreed]
│   ├── system.md                     # actors, scope, data flow [agreed]
│   ├── state-and-presence.md         # heartbeats, presence, status colors [agreed]
│   ├── security.md                   # trust boundaries, auth, keys, risks [agreed]
│   ├── configuration.md              # server and device settings [agreed]
│   └── roadmap.md                    # deferred features and ideas [living]
├── decisions/
│   ├── README.md                     # ADR rules, index, template [living]
│   ├── 0001-factory-assigned-device-id.md
│   ├── 0002-shared-device-api-token.md
│   ├── 0003-device-certificates-and-public-keys.md
│   ├── 0004-ephemeral-presence.md
│   ├── 0005-device-hello-telemetry-endpoints.md
│   └── 0006-postgresql-functions-for-api-operations.md
├── database/
│   ├── README.md                     # conventions, ER diagram, invariants [agreed]
│   ├── users-and-access.md           # users, ownership links, roles [agreed]
│   ├── devices.md                    # device identity and registration [agreed]
│   ├── telemetry.md                  # storage, indexing, limits [agreed]
│   └── scenarios.md                  # inactive scenarios table [placeholder]
├── api/
│   ├── README.md                     # hosts, versioning, conventions [agreed]
│   ├── device-to-server.md           # registration, heartbeat, telemetry [agreed]
│   ├── client-to-server.md           # client device listing [agreed]
│   └── client-to-device.md           # direct snapshot and state updates [agreed]
├── device-kinds/
│   ├── README.md                     # how to describe a device kind [agreed]
│   └── thermometer.md                # first kind for thermometers [draft]
├── frontend/
│   └── README.md                     # SPA behavior, statuses, refresh [living]
└── operations/
    └── deployment.md                 # proxy, TLS, storage, Redis [agreed]
```

`Agreed` means Stage 1 behavior is decided. `Draft` means direction is known but details are still open. `Placeholder` means the schema is reserved without active behavior. `Living` files are updated as implementation changes.

## Core terms

- **Server**: the self-hosted central application that stores users, devices, and telemetry, serves the frontend, and exposes separate APIs for clients and devices.
- **Device**: one IoT device, currently ESP32-based and self-made.
- **Client**: the user's browser running the frontend.
- **Owner**: the user identified by the email provisioned into a device. The owner is the only user linked to a newly registered device.
- **Kind**: a free-form string declared by a device, such as `thermometer`. It selects the frontend modal and determines how `state` and `telemetry` are interpreted.
- **Heartbeat**: a periodic device-to-server liveness request. The response is normally `200` with an empty body. In the future, a response may contain control parameters for remote management.
- **Presence**: the server's record of when a device last sent a registration or heartbeat. It is ephemeral and stored in memory or Redis, not in PostgreSQL.
- **Telemetry**: a dictionary of measurements produced by a device, for example temperature and humidity. The same word is used for stored telemetry packets and for the immediate readings returned by a device to a client.
- **State**: the dictionary of control parameters held by a device, for example power or brightness. State lives only on the device and is never stored by the server.
- **Snapshot**: the direct device response containing both `state` and `telemetry`.

Terminology rules:

- Use **heartbeat** for the periodic device liveness request.
- Use **Stage 1** when referring to the current implementation scope.
- Use **telemetry** for measurement dictionaries everywhere; do not introduce alternative payload names for them.
- Use **cat** for the creation timestamp column name; its type is `TIMESTAMPTZ`.

## Where to add new information

Use the first matching row. If no file exists yet, create it in the listed location, add it to the documentation map, and keep it focused.

| Kind of information | Where it belongs |
| --- | --- |
| High-level architecture overview and diagrams | `architecture/README.md`; details in `architecture/system.md` |
| Heartbeats, presence, online/offline rules, client status colors | `architecture/state-and-presence.md` |
| Trust boundaries, authentication, keys, known security limits | `architecture/security.md` |
| Environment variables and firmware settings | `architecture/configuration.md` |
| Deferred work, future designs, uncommitted ideas | `architecture/roadmap.md` |
| A chosen approach with tradeoffs, especially a provisional one | New numbered ADR in `decisions/` and update `decisions/README.md` |
| Tables, columns, constraints, indexes, schema invariants | `database/README.md` and the relevant table/group file in `database/` |
| An endpoint or protocol change | The relevant file in `api/` and the catalog in `api/README.md` |
| A device kind's `state`, `telemetry`, UI modal, or behavior | `device-kinds/<kind>.md` and `device-kinds/README.md` |
| Frontend behavior, rendering, refresh rules | `frontend/README.md`; split into subfiles if it grows |
| Deployment topology, proxies, persistence, Redis guidance | `operations/deployment.md` |
| Shared terminology | This file |

## Documentation update rules

1. **Update docs in the same change as the behavior.** A code change that alters an endpoint, schema, setting, scope, or data flow is incomplete until the affected docs are updated.
2. **Put each fact in one place.** Other files link to it instead of copying it. If a fact spans topics, keep the full explanation in the owning file and summarize only what is needed elsewhere.
3. **Prefer extending an existing file.** Split a file only when it covers multiple independent topics or becomes hard to scan. When creating or moving files, update the map above and fix inbound links.
4. **Record choices, not only descriptions.** Resolved architecture questions and deliberate provisional choices go into an ADR. Mark temporary decisions as provisional and explain the limitation.
5. **Do not lose out-of-scope ideas.** If work reveals a useful feature, edge case, or deferred design that is not part of the current stage, add it to `architecture/roadmap.md`.
6. **Keep stage boundaries explicit.** Do not describe future remote control, sharing, scenarios, IPv6, or decentralized behavior as if it already exists in Stage 1.
7. **Document contracts, not unfinished implementation.** In particular, do not copy placeholder types or demo requests from `web/` or unfinished code from `api/` into the docs.
8. **Keep entries compact and concrete.** Use tables for settings and catalogs, short examples for payloads, and links to the owning document instead of repeating background.
9. **Close the loop before finishing a task.** Check the map, update the relevant files, mark drafts as agreed when finalized, and remove contradictions or stale "planned" notes.

Minimum completion checklist for any component change:

- Identify every map row affected by the change.
- Update the owning file and any catalog or index that links to it.
- Add an ADR if the change resolves an architectural choice or introduces a provisional tradeoff.
- Add anything deferred to the roadmap.
- Verify that examples, field names, paths, setting names, and status colors match across all touched files.
