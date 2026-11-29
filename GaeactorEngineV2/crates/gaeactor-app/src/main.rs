mod config;
mod http_app;
mod tracing_support;

use anyhow::Context;
use gaeactor_runtime::SharedSimulationRuntime;
use tokio::net::TcpListener;
use tracing::info;

use crate::{config::HttpConfig, http_app::build_http_app, tracing_support::init_tracing};

#[tokio::main]
async fn main() -> anyhow::Result<()> {
    init_tracing();

    let bind_addr = HttpConfig::from_env()
        .bind_addr()
        .context("failed to parse bind address")?;
    let runtime = SharedSimulationRuntime::new();
    let app = build_http_app(runtime);
    let listener = TcpListener::bind(bind_addr)
        .await
        .with_context(|| format!("failed to bind {bind_addr}"))?;

    info!("gaeactor-app listening on {bind_addr}");
    axum::serve(listener, app)
        .await
        .context("HTTP server exited unexpectedly")?;

    Ok(())
}
