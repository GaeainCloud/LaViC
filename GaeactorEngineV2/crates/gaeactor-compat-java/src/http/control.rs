use axum::{Json, extract::State, response::IntoResponse};
use serde_json::Value;

use crate::{
    adapters,
    dto::{
        ActionDto, ActionReturnDto, AgentOperateDto, AgentOperateReturnDto, AgentTransDto,
        AgentTransReturnDto, AgentTransTargetReturnDto, AgentsDtDto, FormationsAgentsChangeDto,
        HandleAgentsDto, HandleAgentsReturnDto, PoiCmdDto, PoiCmdRsaDto, ProgressCtrlDto,
        RecordCtrlDto, ReviewDto, RunningSpeedDto, ScriptContentDto, ScriptContentResponseDto,
        ScriptDebugModeDto, ScriptVersionDto, SimulationCtrlDto, SimulationCtrlReturnDto,
        StatusDto,
    },
    http::state::CompatJavaState,
};

pub(crate) async fn progress_ctrl(
    State(state): State<CompatJavaState>,
    Json(payload): Json<ProgressCtrlDto>,
) -> impl IntoResponse {
    Json::<SimulationCtrlReturnDto>(adapters::map_control_state(
        state
            .runtime
            .apply_progress(adapters::map_progress(payload)),
    ))
}

pub(crate) async fn running_speed(
    State(state): State<CompatJavaState>,
    Json(payload): Json<RunningSpeedDto>,
) -> impl IntoResponse {
    let request = payload.clone();
    Json::<RunningSpeedDto>(adapters::map_running_speed_response(
        &request,
        state
            .runtime
            .apply_progress(adapters::map_running_speed(payload)),
    ))
}

pub(crate) async fn agent_action(
    State(state): State<CompatJavaState>,
    Json(payload): Json<ActionDto>,
) -> impl IntoResponse {
    let (request, command) = adapters::map_action(payload);
    let result = state.runtime.apply_poi_command(command);
    Json::<ActionReturnDto>(adapters::map_action_response(request, &result))
}

pub(crate) async fn poi_cmd(
    State(state): State<CompatJavaState>,
    Json(payload): Json<PoiCmdDto>,
) -> impl IntoResponse {
    let response_payload = payload.clone();
    let result = state
        .runtime
        .apply_poi_command(adapters::map_poi_command(payload));
    Json(adapters::map_poi_command_response(
        response_payload,
        &result,
    ))
}

pub(crate) async fn poi_cmd_rsa(
    State(state): State<CompatJavaState>,
    Json(payload): Json<PoiCmdRsaDto>,
) -> impl IntoResponse {
    let response_payload = adapters::map_poi_command_rsa_payload(&payload).unwrap_or_default();
    let command = adapters::map_poi_command_rsa(payload).unwrap_or_default();
    let result = state.runtime.apply_poi_command(command);
    Json(adapters::map_poi_command_response(
        response_payload,
        &result,
    ))
}

pub(crate) async fn simulation_review(
    State(state): State<CompatJavaState>,
    Json(payload): Json<ReviewDto>,
) -> impl IntoResponse {
    state.runtime.load_review(adapters::map_review(payload));
    Json(StatusDto {
        status: "ok".to_string(),
    })
}

pub(crate) async fn agent_operate(
    State(state): State<CompatJavaState>,
    Json(payload): Json<AgentOperateDto>,
) -> impl IntoResponse {
    let applied = state
        .runtime
        .apply_agent_operate(payload.agent_id.clone(), payload.operate.clone());
    Json::<AgentOperateReturnDto>(adapters::map_agent_operate_response(payload, applied))
}

pub(crate) async fn formations_agents_set(
    State(state): State<CompatJavaState>,
    Json(payload): Json<FormationsAgentsChangeDto>,
) -> impl IntoResponse {
    Json::<FormationsAgentsChangeDto>(adapters::map_formations_agents_change_response(
        state
            .runtime
            .apply_formations_agents_changes(adapters::map_formations_agents_change(payload)),
    ))
}

pub(crate) async fn progress_review_ctrl(
    State(state): State<CompatJavaState>,
    Json(payload): Json<SimulationCtrlDto>,
) -> impl IntoResponse {
    Json::<SimulationCtrlReturnDto>(adapters::map_control_state(
        state
            .runtime
            .control_review(adapters::map_review_control(payload)),
    ))
}

pub(crate) async fn set_handle_agents(
    State(state): State<CompatJavaState>,
    Json(payload): Json<HandleAgentsDto>,
) -> impl IntoResponse {
    Json::<HandleAgentsReturnDto>(adapters::map_handle_agents_result(
        state
            .runtime
            .apply_handle_agent_assignments(adapters::map_handle_agents(payload)),
    ))
}

pub(crate) async fn record_ctrl(
    State(state): State<CompatJavaState>,
    Json(payload): Json<RecordCtrlDto>,
) -> impl IntoResponse {
    Json(RecordCtrlDto {
        ctrl: state.runtime.set_record_enabled(payload.ctrl),
    })
}

pub(crate) async fn set_agents_dt(
    State(state): State<CompatJavaState>,
    Json(payload): Json<AgentsDtDto>,
) -> impl IntoResponse {
    Json::<AgentsDtDto>(adapters::map_agents_dt_response(
        state
            .runtime
            .set_agents_dt(adapters::map_agents_dt(payload)),
    ))
}

pub(crate) async fn set_script_version(
    State(state): State<CompatJavaState>,
    Json(payload): Json<ScriptVersionDto>,
) -> impl IntoResponse {
    Json::<ScriptVersionDto>(ScriptVersionDto {
        version_code: state.runtime.set_script_version_code(payload.version_code),
    })
}

pub(crate) async fn update_script_content(
    State(state): State<CompatJavaState>,
    Json(payload): Json<ScriptContentDto>,
) -> impl IntoResponse {
    let request = payload.clone();
    let scripts = state
        .runtime
        .update_script_content(adapters::map_script_content(payload));
    let script_type = if request.script_type.trim().is_empty() {
        None
    } else {
        Some(request.script_type)
    };

    Json::<ScriptContentResponseDto>(adapters::map_script_content_response(
        request.agent_id,
        script_type,
        scripts,
    ))
}

pub(crate) async fn set_script_debug_mode(
    State(state): State<CompatJavaState>,
    Json(payload): Json<ScriptDebugModeDto>,
) -> impl IntoResponse {
    let (enabled, agent_id) = adapters::map_script_debug_mode(payload);
    let (enabled, agent_id) = state.runtime.set_script_debug_mode(enabled, agent_id);
    Json::<ScriptDebugModeDto>(adapters::map_script_debug_mode_response(enabled, agent_id))
}

pub(crate) async fn agent_info_trans(
    State(state): State<CompatJavaState>,
    Json(payload): Json<AgentTransDto>,
) -> impl IntoResponse {
    let payload = adapters::map_agent_trans(payload);
    Json::<AgentTransReturnDto>(adapters::map_agent_trans_response(
        state.runtime.apply_agent_trans(
            payload.agent_id,
            payload.sensingmediamodsig,
            payload.transswitch,
            payload.bset,
        ),
    ))
}

pub(crate) async fn agent_info_trans_target(
    State(state): State<CompatJavaState>,
    Json(payload): Json<AgentTransDto>,
) -> impl IntoResponse {
    let request = adapters::map_agent_trans(payload);
    let response = state.runtime.apply_agent_trans_target(
        request.agent_id.clone(),
        request.sensingmediamodsig.clone(),
        request.selecttargetid.clone(),
    );
    Json::<AgentTransTargetReturnDto>(adapters::map_agent_trans_target_response(
        &request, response,
    ))
}

pub(crate) async fn system_evaluate_plan(
    State(state): State<CompatJavaState>,
    Json(payload): Json<Value>,
) -> impl IntoResponse {
    state
        .runtime
        .submit_evaluation_plan(adapters::map_evaluation_plan(payload));
    Json(StatusDto {
        status: "ok".to_string(),
    })
}

pub(crate) async fn healthz() -> impl IntoResponse {
    Json(StatusDto {
        status: "ok".to_string(),
    })
}
