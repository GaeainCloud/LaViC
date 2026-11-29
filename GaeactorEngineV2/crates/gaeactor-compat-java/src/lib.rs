pub mod adapters;
pub mod dto;
pub mod http;

use axum::Router;
use gaeactor_runtime::SharedSimulationRuntime;

pub fn build_router(runtime: SharedSimulationRuntime) -> Router {
    http::build_router(runtime)
}
