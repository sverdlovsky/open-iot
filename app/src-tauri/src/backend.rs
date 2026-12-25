use crate::config::{Config, HTTP_PORT, NODE_PORT};
use crate::storage::{Database, HelloInput, StorageError, TelemetryPacketInput};
use anyhow::{Context, Result};
use axum::extract::DefaultBodyLimit;
use axum::http::StatusCode;
use axum::response::{IntoResponse, Response};
use axum::routing::{get, post};
use axum::{Json, Router};
use serde::Deserialize;
use serde_json::{json, Value};
use socket2::{Domain, Socket, Type};
use std::net::{Ipv4Addr, SocketAddr, TcpListener as StdTcpListener};
use std::time::{SystemTime, UNIX_EPOCH};
use tokio::net::TcpListener;
use tower_http::cors::CorsLayer;

#[derive(Clone)]
pub struct BackendState {
    pub db: Database,
    pub local_node_id: String,
}

pub async fn run(state: BackendState, config: Config) -> Result<()> {
    let node_api = Router::new()
        .route("/health", get(health))
        .route("/api/devices", get(list_devices))
        .with_state(state.clone())
        .layer(CorsLayer::permissive());

    let device_api = Router::new()
        .route("/hello", post(hello))
        .route("/telemetry", post(telemetry))
        .with_state(state)
        .layer(DefaultBodyLimit::max(64 * 1024));

    let local_listener = TcpListener::bind(("127.0.0.1", HTTP_PORT))
        .await
        .with_context(|| format!("Failed to bind local Node API on 127.0.0.1:{HTTP_PORT}"))?;

    let mut tasks = Vec::new();
    tasks.push(tokio::spawn(async move {
        if let Err(error) = axum::serve(local_listener, node_api).await {
            tracing::error!(error = %error, "Node API server stopped");
        }
    }));

    if config.listen_ipv4 {
        let addr = SocketAddr::from((Ipv4Addr::UNSPECIFIED, NODE_PORT));
        let listener = bind_listener(addr, false)
            .with_context(|| format!("Failed to bind device API on {addr}"))?;
        let ipv4_api = device_api.clone();
        tasks.push(tokio::spawn(async move {
            if let Err(error) = axum::serve(listener, ipv4_api).await {
                tracing::error!(error = %error, "Device API IPv4 server stopped");
            }
        }));
    }

    if config.listen_ipv6 {
        let addr = SocketAddr::from((std::net::Ipv6Addr::UNSPECIFIED, NODE_PORT));
        let listener = bind_listener(addr, true)
            .with_context(|| format!("Failed to bind device API on {addr}"))?;
        tasks.push(tokio::spawn(async move {
            if let Err(error) = axum::serve(listener, device_api).await {
                tracing::error!(error = %error, "Device API IPv6 server stopped");
            }
        }));
    }

    for task in tasks {
        let _ = task.await;
    }
    Ok(())
}

fn bind_listener(addr: SocketAddr, ipv6_only: bool) -> Result<TcpListener> {
    let domain = if addr.is_ipv4() {
        Domain::IPV4
    } else {
        Domain::IPV6
    };
    let socket = Socket::new(domain, Type::STREAM, None)?;
    if addr.is_ipv6() {
        socket.set_only_v6(ipv6_only)?;
    }
    socket.set_reuse_address(true)?;
    socket.bind(&addr.into())?;
    socket.listen(1024)?;
    let listener: StdTcpListener = socket.into();
    listener.set_nonblocking(true)?;
    Ok(TcpListener::from_std(listener)?)
}

async fn health() -> StatusCode {
    StatusCode::OK
}

async fn list_devices(
    axum::extract::State(state): axum::extract::State<BackendState>,
) -> Response {
    match state.db.devices().await {
        Ok(value) => Json(value).into_response(),
        Err(error) => {
            log_storage_error("Failed to list devices", error);
            internal_error()
        }
    }
}

#[derive(Deserialize)]
struct HelloRequest {
    id: i32,
    ip: String,
    name: String,
    kind: String,
    #[serde(default)]
    room: Option<String>,
}

async fn hello(
    axum::extract::State(state): axum::extract::State<BackendState>,
    Json(request): Json<HelloRequest>,
) -> Response {
    if request.ip.parse::<Ipv4Addr>().is_err() {
        return api_error(
            StatusCode::BAD_REQUEST,
            "invalid_request",
            "Field `ip` must be a valid IPv4 address",
        );
    }
    if request.name.trim().is_empty() {
        return api_error(
            StatusCode::BAD_REQUEST,
            "invalid_request",
            "Field `name` must not be empty",
        );
    }
    if request.kind.trim().is_empty() {
        return api_error(
            StatusCode::BAD_REQUEST,
            "invalid_request",
            "Field `kind` must not be empty",
        );
    }

    let input = HelloInput {
        id: request.id,
        ip: request.ip,
        name: request.name,
        kind: request.kind,
        room: request.room,
    };

    if let Err(error) = state.db.hello(&state.local_node_id, input).await {
        log_storage_error("Failed to register device", error);
        return internal_error();
    }

    let time = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap_or_default()
        .as_secs() as i64;
    Json(json!({ "time": time })).into_response()
}

#[derive(Deserialize)]
struct TelemetryRequest {
    device_id: i32,
    #[serde(default)]
    packets: Vec<TelemetryPacketRequest>,
}

#[derive(Deserialize)]
struct TelemetryPacketRequest {
    cat: i64,
    payload: Value,
}

async fn telemetry(
    axum::extract::State(state): axum::extract::State<BackendState>,
    Json(request): Json<TelemetryRequest>,
) -> Response {
    if request.packets.is_empty() {
        return StatusCode::OK.into_response();
    }
    if request.packets.iter().any(|packet| packet.cat <= 0) {
        return api_error(
            StatusCode::BAD_REQUEST,
            "invalid_request",
            "Field `cat` must be a positive integer",
        );
    }

    let packets: Vec<TelemetryPacketInput> = request
        .packets
        .into_iter()
        .map(|packet| TelemetryPacketInput {
            cat: packet.cat,
            payload: packet.payload,
        })
        .collect();

    match state.db.telemetry(request.device_id, &packets).await {
        Ok(()) => StatusCode::OK.into_response(),
        Err(StorageError::HelloRequired) => api_error(
            StatusCode::NOT_FOUND,
            "hello_required",
            "Device is not registered; send hello again",
        ),
        Err(error) => {
            log_storage_error("Failed to store telemetry", error);
            internal_error()
        }
    }
}

fn log_storage_error(message: &str, error: StorageError) {
    match error {
        StorageError::HelloRequired => tracing::warn!("{message}: hello required"),
        StorageError::Other(error) => tracing::error!(error = %error, "{message}"),
    }
}

fn internal_error() -> Response {
    api_error(
        StatusCode::INTERNAL_SERVER_ERROR,
        "internal_error",
        "Internal server error",
    )
}

fn api_error(status: StatusCode, code: &'static str, message: &'static str) -> Response {
    (
        status,
        Json(json!({
            "error": {
                "code": code,
                "message": message,
            }
        })),
    )
        .into_response()
}
