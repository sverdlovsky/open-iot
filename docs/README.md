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

- `api/` currently implements the Stage 1 device endpoints (`/v1/dev/hello` and `/v1/dev/telemetry`); the remaining Stage 1 endpoints are not implemented yet. The documentation remains the source of truth for contracts, types, and behavior.
- The frontend has a visual-only implementation. Element layout and styling are usable as a UI reference, but scripts, requests, logic, and the types in `web/src/lib/stores.ts` are not final contracts. Do not document or preserve them as behavior unless the task explicitly implements them.
- `.config/postgres/init.sql` defines the current database schema.

## Documentation map

| File | Covers | Read when | Status |
| --- | --- | --- | --- |
| `architecture/system.md` | Actors, centralized Stage 1, triangular data flow, scope boundaries | You need the big picture or component responsibilities | Agreed |
| `architecture/state-and-presence.md` | Heartbeats, presence, telemetry timing, frontend status colors, offline behavior | You touch presence, device polling, status rendering, or telemetry flow | Agreed |
| `architecture/security.md` | Trust boundaries, client and device authentication, device keys, known risks | You touch auth, device registration, keys, or network exposure | Agreed |
| `architecture/configuration.md` | Server environment variables and device firmware settings with defaults | You add or use configuration | Agreed |
| `architecture/roadmap.md` | Deferred features, remote control via heartbeat responses, decentralized mode, ideas | Something is outside Stage 1 or you need future context | Living |
| `decisions/README.md` | Decision record rules, index, and template | You make or inspect an architectural decision | Living |
| `database/README.md` | Schema conventions, entity overview, invariants | You touch the data model or queries | Agreed |
| `database/users-and-access.md` | Users, ownership, links, roles, automatic user creation | You work with ownership or access | Agreed |
| `database/devices.md` | Device identity, registration upsert, addresses, public keys | You work with device storage or registration | Agreed |
| `database/telemetry.md` | Telemetry storage, indexing, retention status, limits | You store or query telemetry | Agreed |
| `database/scenarios.md` | Inactive scenario table and future caveats | You need the scenarios schema | Placeholder |
| `api/README.md` | API hosts, versioning, conventions, endpoint catalog | You design, implement, or call any endpoint | Agreed |
| `api/device-to-server.md` | Device registration and heartbeat with optional telemetry | You work on device-to-server endpoints or firmware calls | Agreed |
| `api/client-to-server.md` | Client device listing | You work on browser-to-server endpoints | Agreed |
| `api/client-to-device.md` | Direct client-to-device snapshot and state updates | You work on device HTTP servers or direct frontend calls | Agreed |
| `device-kinds/README.md` | Rules for describing device kinds and kind-specific schemas | You add or change a device kind | Agreed |
| `device-kinds/thermometer.md` | First device kind for indoor and outdoor thermometers | You work on thermometers or the weather widget | Draft |
| `frontend/README.md` | SPA structure, UI behavior, status display, data refreshes | You work on the frontend | Living |
| `operations/deployment.md` | Proxying, TLS, storage, Redis, and process deployment | You deploy or configure the system | Agreed |

`Agreed` documents describe decided Stage 1 behavior. `Draft` documents contain known direction with details still to be fixed. `Placeholder` documents describe reserved schema without active behavior. `Living` documents are expected to be updated as implementation progresses.

## Core terms

- **Server** — the self-hosted central application that stores users, devices, and telemetry, serves the frontend, and exposes separate APIs for clients and devices.
- **Device** — one IoT device, currently ESP32-based and self-made.
- **Client** — the user's browser running the frontend.
- **Owner** — the user identified by the email provisioned into a device. The owner is the only user linked to a newly registered device.
- **Kind** — a free-form string declared by a device, such as `thermometer`. It selects the frontend modal and determines how `state` and `telemetry` are interpreted.
- **Heartbeat** — a periodic device-to-server liveness request. The response is normally `200` with an empty body. In the future, a response may contain control parameters for remote management.
- **Presence** — the server's record of when a device last sent a registration or heartbeat. It is ephemeral and stored in memory or Redis, not in PostgreSQL.
- **Telemetry** — a dictionary of measurements produced by a device, for example temperature and humidity. The same word is used for stored telemetry packets and for the immediate readings returned by a device to a client.
- **State** — the dictionary of control parameters held by a device, for example power or brightness. State lives only on the device and is never stored by the server.
- **Snapshot** — the direct device response containing both `state` and `telemetry`.

Terminology rules:

- Use **heartbeat** for the periodic device liveness request.
- Use **Stage 1** when referring to the current implementation scope.
- Use **telemetry** for measurement dictionaries everywhere; do not introduce alternative payload names for them.
- Use **cat** for the creation timestamp column name; its type is `TIMESTAMPTZ`.

## Where to add new information

Use the first matching row. If no file exists yet, create it in the listed location, add it to the documentation map, and keep it focused.

| Kind of information | Where it belongs |
| --- | --- |
| Component responsibilities, data flow, stage scope | `architecture/system.md` |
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

