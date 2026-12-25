use crate::config::Config;
use anyhow::Result;
use serde::Serialize;
use serde_json::{json, Value};
use sqlx::postgres::PgPoolOptions;
use sqlx::sqlite::{SqliteConnectOptions, SqlitePoolOptions};
use sqlx::{PgPool, SqlitePool};
use std::path::Path;
use std::time::{SystemTime, UNIX_EPOCH};

const SQLITE_SCHEMA: &str = include_str!("../../../.config/sqlite/init.sql");

#[derive(Clone)]
pub enum Database {
    Sqlite(SqlitePool),
    Postgres(PgPool),
}

pub struct HelloInput {
    pub id: i32,
    pub ip: String,
    pub name: String,
    pub kind: String,
    pub room: Option<String>,
}

#[derive(Clone, Serialize)]
pub struct TelemetryPacketInput {
    pub cat: i64,
    pub payload: Value,
}

#[derive(Serialize)]
struct DeviceRecord {
    id: i32,
    ip: String,
    name: String,
    kind: String,
    room: Option<String>,
    last_seen: Option<i64>,
}

pub enum StorageError {
    HelloRequired,
    Other(anyhow::Error),
}

impl From<sqlx::Error> for StorageError {
    fn from(error: sqlx::Error) -> Self {
        Self::Other(error.into())
    }
}

impl From<anyhow::Error> for StorageError {
    fn from(error: anyhow::Error) -> Self {
        Self::Other(error)
    }
}

impl From<serde_json::Error> for StorageError {
    fn from(error: serde_json::Error) -> Self {
        Self::Other(error.into())
    }
}

impl Database {
    pub async fn connect(config: &Config, sqlite_path: &Path) -> Result<(Self, String)> {
        let database = if let Some(url) = &config.database_url {
            let pool = PgPoolOptions::new()
                .max_connections(5)
                .connect(url.as_str())
                .await?;
            Self::Postgres(pool)
        } else {
            if let Some(parent) = sqlite_path.parent() {
                std::fs::create_dir_all(parent)?;
            }
            let options = SqliteConnectOptions::new()
                .filename(sqlite_path)
                .create_if_missing(true)
                .foreign_keys(true);
            let pool = SqlitePoolOptions::new()
                .max_connections(5)
                .connect_with(options)
                .await?;
            sqlx::raw_sql(SQLITE_SCHEMA).execute(&pool).await?;
            Self::Sqlite(pool)
        };

        let node_id = database.ensure_local_node().await?;
        Ok((database, node_id))
    }

    async fn ensure_local_node(&self) -> Result<String> {
        let existing: Option<(String,)> = match self {
            Self::Sqlite(pool) => {
                sqlx::query_as("SELECT id FROM Nodes ORDER BY cat ASC, id ASC LIMIT 1")
                    .fetch_optional(pool)
                    .await?
            }
            Self::Postgres(pool) => {
                sqlx::query_as("SELECT id FROM Nodes ORDER BY cat ASC, id ASC LIMIT 1")
                    .fetch_optional(pool)
                    .await?
            }
        };

        if let Some((id,)) = existing {
            return Ok(id);
        }

        let id = generate_node_id();
        match self {
            Self::Sqlite(pool) => {
                sqlx::query("INSERT INTO Nodes (id, ip) VALUES (?, ?)")
                    .bind(&id)
                    .bind("127.0.0.1")
                    .execute(pool)
                    .await?;
            }
            Self::Postgres(pool) => {
                sqlx::query("INSERT INTO Nodes (id, ip) VALUES ($1, $2::inet)")
                    .bind(&id)
                    .bind("127.0.0.1")
                    .execute(pool)
                    .await?;
            }
        }

        Ok(id)
    }

    pub async fn hello(&self, node_id: &str, input: HelloInput) -> Result<(), StorageError> {
        match self {
            Self::Sqlite(pool) => {
                sqlx::query(
                    "INSERT INTO Devices (id, node, ip, name, kind, room)
                     VALUES (?, ?, ?, ?, ?, ?)
                     ON CONFLICT (id) DO UPDATE SET
                         ip = excluded.ip,
                         name = excluded.name,
                         kind = excluded.kind,
                         room = excluded.room",
                )
                .bind(input.id)
                .bind(node_id)
                .bind(&input.ip)
                .bind(&input.name)
                .bind(&input.kind)
                .bind(&input.room)
                .execute(pool)
                .await?;
            }
            Self::Postgres(pool) => {
                sqlx::query("SELECT device_hello($1, $2, $3::inet, $4, $5, $6)")
                    .bind(node_id)
                    .bind(input.id)
                    .bind(&input.ip)
                    .bind(&input.name)
                    .bind(&input.kind)
                    .bind(&input.room)
                    .execute(pool)
                    .await?;
            }
        }

        Ok(())
    }

    pub async fn telemetry(
        &self,
        device_id: i32,
        packets: &[TelemetryPacketInput],
    ) -> Result<(), StorageError> {
        match self {
            Self::Sqlite(pool) => {
                let exists: Option<(i32,)> =
                    sqlx::query_as("SELECT id FROM Devices WHERE id = ?")
                        .bind(device_id)
                        .fetch_optional(pool)
                        .await?;
                if exists.is_none() {
                    return Err(StorageError::HelloRequired);
                }

                let mut tx = pool.begin().await?;
                for packet in packets {
                    let payload = serde_json::to_string(&packet.payload)?;
                    sqlx::query(
                        "INSERT OR IGNORE INTO Telemetry (cat, device, payload)
                         VALUES (?, ?, ?)",
                    )
                    .bind(packet.cat)
                    .bind(device_id)
                    .bind(payload)
                    .execute(&mut *tx)
                    .await?;
                }
                tx.commit().await?;
            }
            Self::Postgres(pool) => {
                let packets_json = serde_json::to_string(packets)?;
                let result = sqlx::query("SELECT device_telemetry($1, $2::jsonb)")
                    .bind(device_id)
                    .bind(packets_json)
                    .execute(pool)
                    .await;
                if let Err(error) = result {
                    if is_unknown_device_error(&error) {
                        return Err(StorageError::HelloRequired);
                    }
                    return Err(StorageError::Other(error.into()));
                }
            }
        }

        Ok(())
    }

    pub async fn devices(&self) -> Result<Value, StorageError> {
        match self {
            Self::Sqlite(pool) => {
                let rows: Vec<(i32, String, String, String, Option<String>, Option<i64>)> =
                    sqlx::query_as(
                        "SELECT
                             d.id,
                             d.ip,
                             d.name,
                             d.kind,
                             d.room,
                             (SELECT MAX(t.cat) FROM Telemetry t WHERE t.device = d.id) AS last_seen
                         FROM Devices d
                         ORDER BY d.id",
                    )
                    .fetch_all(pool)
                    .await?;

                let devices: Vec<DeviceRecord> = rows
                    .into_iter()
                    .map(
                        |(id, ip, name, kind, room, last_seen)| DeviceRecord {
                            id,
                            ip,
                            name,
                            kind,
                            room,
                            last_seen,
                        },
                    )
                    .collect();

                let indoor_temperature = latest_temperature_sqlite(pool, "thermometer_indoor").await?;
                let outdoor_temperature =
                    latest_temperature_sqlite(pool, "thermometer_outdoor").await?;

                Ok(json!({
                    "devices": devices,
                    "indoor_temperature": indoor_temperature,
                    "outdoor_temperature": outdoor_temperature,
                }))
            }
            Self::Postgres(pool) => {
                let (response,): (String,) = sqlx::query_as("SELECT get_devices()::text")
                    .fetch_one(pool)
                    .await?;
                let value: Value = serde_json::from_str(&response)?;
                Ok(value)
            }
        }
    }
}

async fn latest_temperature_sqlite(pool: &SqlitePool, kind: &str) -> Result<Option<f64>, sqlx::Error> {
    let row: Option<(Option<f64>,)> = sqlx::query_as(
        "SELECT json_extract(t.payload, '$.t')
         FROM Telemetry t
         JOIN Devices d ON d.id = t.device
         WHERE d.kind = ?
           AND json_extract(t.payload, '$.t') IS NOT NULL
         ORDER BY t.cat DESC
         LIMIT 1",
    )
    .bind(kind)
    .fetch_optional(pool)
    .await?;

    Ok(row.and_then(|(value,)| value))
}

fn is_unknown_device_error(error: &sqlx::Error) -> bool {
    match error {
        sqlx::Error::Database(database_error) => database_error.code().as_deref() == Some("23503"),
        _ => false,
    }
}

fn generate_node_id() -> String {
    let nanos = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap_or_default()
        .as_nanos();
    format!("node-{}-{nanos}", std::process::id())
}
