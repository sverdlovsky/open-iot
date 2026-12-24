Open IoT
========

Open IoT is a self-hosted platform for controlling ESP32-based IoT devices from a single-page web client. It combines a centralized server with direct local control:

- the server runs continuously on a home server, stores users, devices, and telemetry, and provides device metadata to clients;
- devices register with the server and send periodic heartbeats with optional telemetry;
- clients connect directly to reachable devices over HTTPS to read state and telemetry or change device parameters.

Stage 1 implements the centralized mode only. Remote control through heartbeat responses, scenarios, device sharing, IPv6, UDP, and decentralized operation are planned in the roadmap.

Technology:

- Backend: Rust (Axum)
- Frontend: SvelteKit
- Database: PostgreSQL 19

Documentation starts at [docs/README.md](docs/README.md). It contains the documentation map, architecture, database, API, configuration, and roadmap.
