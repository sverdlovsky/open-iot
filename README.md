Open IoT
========

Open IoT is a self-hosted, decentralized platform for ESP32-based IoT devices. The client and server are unified into one Tauri application called a Node.

- A Node always runs its backend. In desktop mode it shows the SPA in a Tauri window; with `--server` it runs headless and serves the SPA, API, and `/health` over HTTP on port `4545`.
- Devices such as ESP32-C3 thermometers send `hello` and queued telemetry to their primary Node on port `45454`, keep configuration in NVS, and expose `/health` on port `80` and direct traffic on port `54545`.
- Each Node stores data locally in SQLite by default or PostgreSQL when `DATABASE_URL` is set.
- The web interface reads device metadata and telemetry from the Node database and checks device `/health` directly on refresh.
- There are no accounts, passwords, or traffic encryption in MVP; those were replaced by future synchronization groups and queued group-key encryption.

MVP completion path: an outdoor thermometer (`thermometer_outdoor`, DS18B20 + ESP32-C3) sends temperature to a Node, the Node stores it in SQLite, and the weather widget displays that temperature from the database.

Technology:

- Application: Tauri with a Rust (Axum) backend and SvelteKit frontend
- Storage: SQLite by default, PostgreSQL optional through `DATABASE_URL`
- Firmware: ESP-IDF on ESP32-C3, Mbed TLS planned for encryption

Documentation starts at [docs/README.md](docs/README.md). It contains the documentation map, architecture, database, protocols, device kinds, configuration, and roadmap.
