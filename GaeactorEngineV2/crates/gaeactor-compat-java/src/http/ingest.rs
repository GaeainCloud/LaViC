use axum::{Json, extract::State, response::IntoResponse};
use serde_json::Value;
use tracing::{info, warn};

use crate::{
    adapters,
    dto::{
        AgentListDto, ExperimentDataDto, ExperimentDto, GaeactorBuildDto, GaeactorWeatherDto,
        RuntimeDataDto, StatusDto,
    },
    http::state::CompatJavaState,
};

pub(crate) async fn experiment_start(
    State(state): State<CompatJavaState>,
    Json(payload): Json<ExperimentDto>,
) -> impl IntoResponse {
    let command = adapters::map_experiment(
        payload.doe_config_sig,
        payload.doe_inst_signature,
        payload.operate,
    );
    info!("accepted ExperimentStart request");
    state.runtime.start_experiment(command);
    Json(StatusDto {
        status: "ok".to_string(),
    })
}

pub(crate) async fn agent_data(
    State(state): State<CompatJavaState>,
    Json(payload): Json<AgentListDto>,
) -> impl IntoResponse {
    state
        .runtime
        .ingest_agents(adapters::map_agent_list(payload));
    Json(StatusDto {
        status: "ok".to_string(),
    })
}

pub(crate) async fn runtime_data(
    State(state): State<CompatJavaState>,
    Json(payload): Json<RuntimeDataDto>,
) -> impl IntoResponse {
    let runtime_state = state
        .runtime
        .ingest_runtime_pattern(adapters::map_runtime_data(payload));
    info!(pattern_sig = %runtime_state.agent_runtime_id, "accepted RuntimeData payload");
    Json(StatusDto {
        status: "ok".to_string(),
    })
}

pub(crate) async fn doctrines_config(
    State(state): State<CompatJavaState>,
    Json(payload): Json<Value>,
) -> impl IntoResponse {
    state.runtime.ingest_doctrine(payload);
    Json(StatusDto {
        status: "ok".to_string(),
    })
}

pub(crate) async fn formations_data(
    State(state): State<CompatJavaState>,
    Json(payload): Json<Value>,
) -> impl IntoResponse {
    state.runtime.ingest_formation(payload);
    Json(StatusDto {
        status: "ok".to_string(),
    })
}

pub(crate) async fn input_weather_custom(
    State(state): State<CompatJavaState>,
    Json(payload): Json<GaeactorWeatherDto>,
) -> impl IntoResponse {
    state.runtime.ingest_weather(adapters::map_weather(payload));
    Json(StatusDto {
        status: "ok".to_string(),
    })
}

pub(crate) async fn input_building_custom(
    State(state): State<CompatJavaState>,
    Json(payload): Json<GaeactorBuildDto>,
) -> impl IntoResponse {
    state
        .runtime
        .ingest_building(adapters::map_building(payload));
    Json(StatusDto {
        status: "ok".to_string(),
    })
}

pub(crate) async fn experiment_config(
    State(state): State<CompatJavaState>,
    Json(payload): Json<Value>,
) -> impl IntoResponse {
    if let Err(error) = state
        .runtime
        .ingest_experiment_config(adapters::map_experiment_config(payload.clone()))
    {
        warn!(%error, "failed to normalize ExperimentConfig payload");
    }
    info!(?payload, "accepted ExperimentConfig payload");
    Json(StatusDto {
        status: "ok".to_string(),
    })
}

pub(crate) async fn experiment_data(
    State(state): State<CompatJavaState>,
    Json(payload): Json<ExperimentDataDto>,
) -> impl IntoResponse {
    state
        .runtime
        .ingest_experiment_data(adapters::map_experiment_data(payload));
    Json(StatusDto {
        status: "ok".to_string(),
    })
}
