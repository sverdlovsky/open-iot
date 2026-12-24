// Prevents additional console window on Windows in release, DO NOT REMOVE!!
#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]

use anyhow::{Context, Result};
use axum::{
    Extension, Router,
    body::{Body, Bytes},
    extract::DefaultBodyLimit,
    http::{HeaderMap, HeaderValue, Method, StatusCode, header},
    response::{IntoResponse, Json, Response},
    routing::{get, post},
    serve,
};
use redis::aio::ConnectionManager;
use serde::Deserialize;
use serde_json::json;
use socket2::{Domain, Socket, Type};
use sqlx::postgres::PgPoolOptions;
use std::{
    collections::HashMap,
    env,
    net::{Ipv4Addr, SocketAddr, TcpListener as StdTcpListener},
    sync::{Arc, Mutex},
    time::{Duration, SystemTime, UNIX_EPOCH},
};
use tokio::net::TcpListener;
use tower_http::cors::CorsLayer;

const DEVICE_AUTH_HEADER_PREFIX: &str = "Bearer";
const PRESENCE_REDIS_KEY: &str = "open-iot:presence";

#[derive(Clone)]
struct AppState {
    db: sqlx::Pool<sqlx::Postgres>,
    device_api_token: String,
    max_telemetry_bytes: usize,
    telemetry_min_interval_ms: i64,
    offline_timeout_ms: i64,
    presence: Presence,
}

#[derive(Clone)]
struct Presence {
    redis: Option<ConnectionManager>,
    memory: Arc<Mutex<MemoryPresence>>,
}

#[derive(Default)]
struct MemoryPresence {
    last_seen: HashMap<i32, i64>,
    last_telemetry: HashMap<i32, i64>,
}

impl Presence {
    fn new(redis: Option<ConnectionManager>) -> Self {
        Self {
            redis,
            memory: Arc::new(Mutex::new(MemoryPresence::default())),
        }
    }

    async fn update_last_seen(&self, device_id: i32) -> Result<()> {
        let now = unix_millis();
        if let Some(redis) = &self.redis {
            let mut conn = redis.clone();
            let _: () = redis::cmd("HSET")
                .arg(PRESENCE_REDIS_KEY)
                .arg(device_id)
                .arg(now)
                .query_async(&mut conn)
                .await
                .context("Failed to update device presence in Redis")?;
        } else {
            let mut memory = self.memory.lock().unwrap_or_else(|err| err.into_inner());
            memory.last_seen.insert(device_id, now);
        }
        Ok(())
    }

    async fn last_seen_snapshot_json(&self) -> Result<String> {
        let values: HashMap<String, i64> = if let Some(redis) = &self.redis {
            let mut conn = redis.clone();
            let values: HashMap<String, i64> = redis::cmd("HGETALL")
                .arg(PRESENCE_REDIS_KEY)
                .query_async(&mut conn)
                .await
                .context("Failed to read presence snapshot from Redis")?;
            values
        } else {
            let memory = self.memory.lock().unwrap_or_else(|err| err.into_inner());
            memory
                .last_seen
                .iter()
                .map(|(device_id, timestamp)| (device_id.to_string(), *timestamp))
                .collect()
        };
        serde_json::to_string(&values).context("Failed to serialize presence snapshot")
    }

    async fn last_telemetry(&self, device_id: i32) -> Result<Option<i64>> {
        if let Some(redis) = &self.redis {
            let mut conn = redis.clone();
            let key = last_telemetry_key(device_id);
            let value: Option<i64> = redis::cmd("GET")
                .arg(&key)
                .query_async(&mut conn)
                .await
                .context("Failed to read telemetry rate-limit timestamp from Redis")?;
            Ok(value)
        } else {
            let memory = self.memory.lock().unwrap_or_else(|err| err.into_inner());
            Ok(memory.last_telemetry.get(&device_id).copied())
        }
    }

    async fn set_last_telemetry(&self, device_id: i32, timestamp: i64) -> Result<()> {
        if let Some(redis) = &self.redis {
            let mut conn = redis.clone();
            let key = last_telemetry_key(device_id);
            let _: () = redis::cmd("SET")
                .arg(&key)
                .arg(timestamp)
                .query_async(&mut conn)
                .await
                .context("Failed to update telemetry rate-limit timestamp in Redis")?;
        } else {
            let mut memory = self.memory.lock().unwrap_or_else(|err| err.into_inner());
            memory.last_telemetry.insert(device_id, timestamp);
        }
        Ok(())
    }

    open_iot_lib::run()
}

fn last_telemetry_key(device_id: i32) -> String {
    format!("open-iot:device:{device_id}:telemetry_last")
}

#[derive(Deserialize)]
struct HelloRequest {
    id: i32,
    ip: String,
    pub_key: String,
    owner_email: String,
    name: String,
    kind: String,
    #[serde(default)]
    room: Option<String>,
}

#[derive(Deserialize)]
struct TelemetryRequest {
    id: i32,
    #[serde(default)]
    telemetry: Option<serde_json::Map<String, serde_json::Value>>,
}

#[tokio::main]
async fn main() -> anyhow::Result<()> {
    tracing_subscriber::fmt::init();

    let domain = env::var("DOMAIN").context("Environment variable DOMAIN is not set!")?;
    let dsn = env::var("DATABASE_URL").context("Environment variable DATABASE_URL is not set!")?;
    let device_api_token = env::var("DEVICE_API_TOKEN")
        .context("Environment variable DEVICE_API_TOKEN is not set!")?;
    if device_api_token.is_empty() {
        anyhow::bail!("Environment variable DEVICE_API_TOKEN must not be empty");
    }

    let _device_api_use_subdomain = parse_bool_env("DEVICE_API_USE_SUBDOMAIN", false)?;
    let device_offline_timeout_seconds = parse_u64_env("DEVICE_OFFLINE_TIMEOUT_SECONDS", 900)?;
    let offline_timeout_ms = i64::try_from(device_offline_timeout_seconds)
        .context("Environment variable DEVICE_OFFLINE_TIMEOUT_SECONDS is too large")?
        .saturating_mul(1000);
    let max_telemetry_bytes = usize::try_from(parse_u64_env("MAX_TELEMETRY_BYTES", 4096)?)
        .context("Environment variable MAX_TELEMETRY_BYTES is too large")?;
    let telemetry_min_interval_seconds = parse_u64_env("TELEMETRY_MIN_INTERVAL_SECONDS", 60)?;
    let telemetry_min_interval_ms = i64::try_from(telemetry_min_interval_seconds)
        .context("Environment variable TELEMETRY_MIN_INTERVAL_SECONDS is too large")?
        .saturating_mul(1000);

    let pool = PgPoolOptions::new()
        .max_connections(num_cpus::get() as u32 * 2)
        .idle_timeout(Duration::from_secs(300))
        .connect(dsn.as_str())
        .await
        .context("Failed to connect to Postgres")?;

    let redis = match env::var("REDIS_URL") {
        Ok(url) if !url.is_empty() => {
            let client = redis::Client::open(url.as_str()).context("Invalid REDIS_URL")?;
            let manager = ConnectionManager::new(client)
                .await
                .context("Failed to connect to Redis")?;
            Some(manager)
        }
        _ => None,
    };

    let state = AppState {
        db: pool,
        device_api_token,
        max_telemetry_bytes,
        telemetry_min_interval_ms,
        offline_timeout_ms,
        presence: Presence::new(redis),
    };

    let cors = CorsLayer::new()
        .allow_origin([
            format!("https://{}", domain)
                .parse::<HeaderValue>()
                .unwrap(),
            format!("https://media.{}", domain)
                .parse::<HeaderValue>()
                .unwrap(),
        ])
        .allow_credentials(true)
        .allow_methods([Method::GET, Method::POST])
        .allow_headers([header::CONTENT_TYPE, header::AUTHORIZATION]);

    let device_routes = Router::new()
        .route("/v1/dev/hello", post(hello))
        .route("/v1/dev/telemetry", post(telemetry));

    let app = Router::new()
        .route("/health", get(health))
        .route("/ready", get(ready))
        .route("/v1/devices", get(devices))
        .merge(device_routes.clone())
        .nest("/api", device_routes)
        .layer(DefaultBodyLimit::max(
            max_telemetry_bytes.saturating_add(64 * 1024),
        ))
        .layer(Extension(Arc::new(state)))
        .layer(cors);

    let ipv4 = parse_bool_env("LISTEN_IPV4", true)?;

    let ipv4_listener = if ipv4 {
        let ipv4_addr: SocketAddr = format!(
            "{}:{}",
            env::var("LISTEN_IPV4_ADDR").unwrap_or_else(|_| "0.0.0.0".into()),
            env::var("LISTEN_IPV4_PORT").unwrap_or_else(|_| "8080".into()),
        )
        .parse()
        .context("Invalid IPv4 listen address")?;

        let socket = Socket::new(Domain::IPV4, Type::STREAM, None)?;

        socket.set_reuse_address(true)?;
        socket.bind(&ipv4_addr.into())?;
        socket.listen(1024)?;

        let std_listener: StdTcpListener = socket.into();
        std_listener.set_nonblocking(true)?;

        Some(TcpListener::from_std(std_listener)?)
    } else {
        None
    };

    let ipv6 = parse_bool_env("LISTEN_IPV6", true)?;

    let ipv6_listener = if ipv6 {
        let ipv6_addr: SocketAddr = format!(
            "[{}]:{}",
            env::var("LISTEN_IPV6_ADDR").unwrap_or_else(|_| "::".into()),
            env::var("LISTEN_IPV6_PORT").unwrap_or_else(|_| "8080".into()),
        )
        .parse()
        .context("Invalid IPv6 listen address")?;

        let socket = Socket::new(Domain::IPV6, Type::STREAM, None)?;

        socket.set_only_v6(true)?;
        socket.set_reuse_address(true)?;
        socket.bind(&ipv6_addr.into())?;
        socket.listen(1024)?;

        let std_listener: StdTcpListener = socket.into();
        std_listener.set_nonblocking(true)?;

        Some(TcpListener::from_std(std_listener)?)
    } else {
        None
    };

    match (ipv4_listener, ipv6_listener) {
        (Some(ipv4), Some(ipv6)) => {
            tokio::try_join!(serve(ipv4, app.clone()), serve(ipv6, app),)?;
        }
        (Some(ipv4), None) => {
            serve(ipv4, app).await?;
        }
        (None, Some(ipv6)) => {
            serve(ipv6, app).await?;
        }
        (None, None) => {
            anyhow::bail!("Both LISTEN_IPV4 and LISTEN_IPV6 are disabled");
        }
    }

    Ok(())
}

fn parse_bool_env(name: &str, default: bool) -> Result<bool> {
    match env::var(name) {
        Ok(value) if value.eq_ignore_ascii_case("true") => Ok(true),
        Ok(value) if value.eq_ignore_ascii_case("false") => Ok(false),
        Ok(value) => {
            anyhow::bail!("Environment variable {name} must be true or false, got {value:?}")
        }
        Err(env::VarError::NotPresent) => Ok(default),
        Err(err) => Err(err).with_context(|| format!("Invalid environment variable {name}")),
    }
}

fn parse_u64_env(name: &str, default: u64) -> Result<u64> {
    match env::var(name) {
        Ok(value) => value
            .parse::<u64>()
            .with_context(|| format!("Environment variable {name} must be a non-negative integer")),
        Err(env::VarError::NotPresent) => Ok(default),
        Err(err) => Err(err).with_context(|| format!("Invalid environment variable {name}")),
    }
}

async fn health() -> StatusCode {
    StatusCode::OK
}

async fn ready() -> StatusCode {
    StatusCode::OK
}

async fn devices(headers: HeaderMap, Extension(state): Extension<Arc<AppState>>) -> Response {
    let email = match headers.get("x-user-email") {
        Some(email) => email.to_str().unwrap().to_owned(),
        None => {
            return api_error(
                StatusCode::UNAUTHORIZED,
                "unauthorized",
                "Missing X-User-Email header",
            );
        }
    };

    let presence_json = match state.presence.last_seen_snapshot_json().await {
        Ok(value) => value,
        Err(err) => {
            tracing::error!(error = %err, "Failed to read presence snapshot");
            return internal_error();
        }
    };

    let response_json: (String,) =
        match sqlx::query_as("SELECT get_devices($1, $2::jsonb, $3, $4)::text")
            .bind(&email)
            .bind(&presence_json)
            .bind(state.offline_timeout_ms)
            .fetch_one(&state.db)
            .await
        {
            Ok(row) => row,
            Err(err) => {
                tracing::error!(error = %err, "Failed to list devices");
                return internal_error();
            }
        };

    match Response::builder()
        .status(StatusCode::OK)
        .header(header::CONTENT_TYPE, "application/json")
        .body(Body::from(response_json.0))
    {
        Ok(response) => response,
        Err(err) => {
            tracing::error!(error = %err, "Failed to build devices response");
            internal_error()
        }
    }
}

async fn hello(
    headers: HeaderMap,
    Extension(state): Extension<Arc<AppState>>,
    body: Bytes,
) -> Response {
    if let Err(response) = authorize_device(&headers, &state.device_api_token) {
        return response;
    }

    let payload: HelloRequest = match serde_json::from_slice(&body) {
        Ok(payload) => payload,
        Err(err) => {
            return api_error(
                StatusCode::BAD_REQUEST,
                "invalid_request",
                format!("Invalid JSON body: {err}"),
            );
        }
    };

    let ip = match payload.ip.parse::<Ipv4Addr>() {
        Ok(ip) => ip,
        Err(_) => {
            return api_error(
                StatusCode::BAD_REQUEST,
                "invalid_request",
                "Field `ip` must be a valid IPv4 address",
            );
        }
    };

    if payload.pub_key.is_empty() {
        return api_error(
            StatusCode::BAD_REQUEST,
            "invalid_request",
            "Field `pub_key` must not be empty",
        );
    }
    if !is_valid_email(&payload.owner_email) {
        return api_error(
            StatusCode::BAD_REQUEST,
            "invalid_request",
            "Field `owner_email` must be a valid email address",
        );
    }
    if payload.name.is_empty() {
        return api_error(
            StatusCode::BAD_REQUEST,
            "invalid_request",
            "Field `name` must not be empty",
        );
    }
    if payload.kind.is_empty() {
        return api_error(
            StatusCode::BAD_REQUEST,
            "invalid_request",
            "Field `kind` must not be empty",
        );
    }

    if let Err(err) = sqlx::query("SELECT device_hello($1, $2::inet, $3, $4, $5, $6, $7)")
        .bind(payload.id)
        .bind(ip.to_string())
        .bind(&payload.pub_key)
        .bind(&payload.owner_email)
        .bind(&payload.name)
        .bind(&payload.kind)
        .bind(payload.room.as_deref())
        .execute(&state.db)
        .await
    {
        tracing::error!(error = %err, device_id = payload.id, "Failed to register device");
        return internal_error();
    }

    if let Err(err) = state.presence.update_last_seen(payload.id).await {
        tracing::error!(error = %err, device_id = payload.id, "Failed to update presence");
        return internal_error();
    }

    StatusCode::OK.into_response()
}

async fn telemetry(
    headers: HeaderMap,
    Extension(state): Extension<Arc<AppState>>,
    body: Bytes,
) -> Response {
    if let Err(response) = authorize_device(&headers, &state.device_api_token) {
        return response;
    }

    let payload: TelemetryRequest = match serde_json::from_slice(&body) {
        Ok(payload) => payload,
        Err(err) => {
            return api_error(
                StatusCode::BAD_REQUEST,
                "invalid_request",
                format!("Invalid JSON body: {err}"),
            );
        }
    };

    let device_id = payload.id;

    if let Err(err) = state.presence.update_last_seen(device_id).await {
        tracing::error!(error = %err, device_id, "Failed to update presence");
        return internal_error();
    }

    let Some(telemetry) = payload.telemetry else {
        if let Err(err) = sqlx::query("SELECT device_telemetry($1, NULL::jsonb)")
            .bind(device_id)
            .execute(&state.db)
            .await
        {
            if is_unknown_device_error(&err) {
                return hello_required_error();
            }
            tracing::error!(error = %err, device_id, "Failed to validate device heartbeat");
            return internal_error();
        }
        return StatusCode::OK.into_response();
    };

    let telemetry_json = match serde_json::to_string(&telemetry) {
        Ok(value) => value,
        Err(err) => {
            tracing::error!(error = %err, device_id, "Failed to serialize telemetry");
            return internal_error();
        }
    };

    if telemetry_json.len() > state.max_telemetry_bytes {
        return api_error(
            StatusCode::PAYLOAD_TOO_LARGE,
            "telemetry_too_large",
            "Telemetry payload exceeds MAX_TELEMETRY_BYTES",
        );
    }

    let now = unix_millis();
    let last_telemetry = match state.presence.last_telemetry(device_id).await {
        Ok(value) => value,
        Err(err) => {
            tracing::error!(error = %err, device_id, "Failed to read telemetry rate limit");
            return internal_error();
        }
    };

    if let Some(last) = last_telemetry {
        if now.saturating_sub(last) < state.telemetry_min_interval_ms {
            return api_error(
                StatusCode::TOO_MANY_REQUESTS,
                "telemetry_too_frequent",
                "Telemetry submitted too frequently",
            );
        }
    }

    if let Err(err) = sqlx::query("SELECT device_telemetry($1, $2::jsonb)")
        .bind(device_id)
        .bind(&telemetry_json)
        .execute(&state.db)
        .await
    {
        if is_unknown_device_error(&err) {
            return hello_required_error();
        }
        tracing::error!(error = %err, device_id, "Failed to store telemetry");
        return internal_error();
    }

    if let Err(err) = state.presence.set_last_telemetry(device_id, now).await {
        tracing::error!(error = %err, device_id, "Failed to update telemetry rate limit");
        return internal_error();
    }

    StatusCode::OK.into_response()
}

fn authorize_device(headers: &HeaderMap, expected_token: &str) -> Result<(), Response> {
    let value = headers
        .get(header::AUTHORIZATION)
        .and_then(|value| value.to_str().ok())
        .ok_or_else(|| unauthorized_error())?;

    let (scheme, token) = value.split_once(' ').ok_or_else(|| unauthorized_error())?;
    if !scheme.eq_ignore_ascii_case(DEVICE_AUTH_HEADER_PREFIX)
        || !constant_time_eq(token.as_bytes(), expected_token.as_bytes())
    {
        return Err(unauthorized_error());
    }

    Ok(())
}

fn unauthorized_error() -> Response {
    api_error(
        StatusCode::UNAUTHORIZED,
        "unauthorized",
        "Missing or invalid device token",
    )
}

fn hello_required_error() -> Response {
    api_error(
        StatusCode::NOT_FOUND,
        "hello_required",
        "Device is not registered; send hello again",
    )
}

fn internal_error() -> Response {
    api_error(
        StatusCode::INTERNAL_SERVER_ERROR,
        "internal_error",
        "Internal server error",
    )
}

fn is_unknown_device_error(err: &sqlx::Error) -> bool {
    match err {
        sqlx::Error::Database(database_error) => database_error.code().as_deref() == Some("23503"),
        _ => false,
    }
}

fn api_error(status: StatusCode, code: &'static str, message: impl Into<String>) -> Response {
    (
        status,
        Json(json!({
            "error": {
                "code": code,
                "message": message.into(),
            }
        })),
    )
        .into_response()
}

fn constant_time_eq(left: &[u8], right: &[u8]) -> bool {
    if left.len() != right.len() {
        return false;
    }
    left.iter()
        .zip(right)
        .fold(0u8, |acc, (left, right)| acc | (left ^ right))
        == 0
}

fn is_valid_email(email: &str) -> bool {
    match email.split_once('@') {
        Some((local, domain)) => !local.is_empty() && !domain.is_empty() && !domain.contains('@'),
        None => false,
    }
}

fn unix_millis() -> i64 {
    SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap_or_default()
        .as_millis() as i64
}
