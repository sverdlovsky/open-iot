mod backend;
mod config;
mod storage;

use config::Config;
use storage::Database;
use tauri::Manager;

#[cfg_attr(mobile, tauri::mobile_entry_point)]
pub fn run() {
    tracing_subscriber::fmt::init();
    let config = Config::from_env().expect("invalid open-iot configuration");

    tauri::Builder::default()
        .plugin(tauri_plugin_opener::init())
        .setup(move |app| {
            let data_dir = app.path().app_data_dir()?;
            std::fs::create_dir_all(&data_dir)?;
            let sqlite_path = data_dir.join("~/.oiot/database.sqlite");
            let config = config.clone();

            match tauri::async_runtime::block_on(Database::connect(&config, &sqlite_path)) {
                Ok((db, local_node_id)) => {
                    let state = backend::BackendState { db, local_node_id };
                    tauri::async_runtime::spawn(async move {
                        if let Err(error) = backend::run(state, config).await {
                            tracing::error!(error = %error, "Node backend failed");
                        }
                    });
                }
                Err(error) => {
                    tracing::error!(error = %error, "Failed to initialize database");
                }
            }

            Ok(())
        })
        .run(tauri::generate_context!())
        .expect("error while running tauri application");
}
