use axum::{
    Json,
    extract::{Query, State},
    response::IntoResponse,
};

use crate::{
    adapters,
    dto::{
        ActionScriptDto, ActionScriptReturnDto, AgentActionMetricsDto, AgentAttachParentInfosDto,
        AgentFormationsDto, AgentQueryStatusDto, AgentRuntimeQueryDto, AgentSensingmediaInfoDto,
        AgentSensingmediaReturnDto, AgentsDtDto, AgentsLoadedInfosDto, AgentsLoadedInstancesDto,
        AttachAgentsDto, ConsensusParamDto, EdgeInfosDto, EdgeInfosPathQueryDto,
        EdgeInfosPathQueryReturnDto, EdgeInfosQueryDto, EdgeInfosQueryReturnDto, EventWindowDto,
        EventsNumDto, EventsPageDto, EventsPageQueryReturnDto, FlightQueryDto,
        FlightQueryReturnDto, FlightReviewQueryReturnDto, FormationAgentsQueryReturnDto,
        FormationsListDto, GaeactorFormationDto, GeoDataDto, GeoJsonReturnDto, HistoryQueryDto,
        LegacyAgentQueryDto, LoadedExperimentConfigsDto, LogDirDto, OodaScriptDto,
        OodaScriptReturnDto, PatternAgentsLoadedInstancesDto, RecordCtrlDto, ReplayWindowDto,
        ReviewListDto, ReviewSummaryDto, RunningSpeedDto, RuntimeSnapshotDto,
        ScriptContentQueryDto, ScriptContentResponseDto, ScriptVersionDto,
        SeningMediaQueryStatusReturnDto, SensingInfosDto, SensingMediaQueryStatusDto, SimparamDto,
        SimulationCtrlReturnDto, SimulationRangeDto, SimulationReviewRangeDto, StatusDto,
        TargetInfosDto, TargetQueryDto,
    },
    http::state::CompatJavaState,
};

pub(crate) async fn agent_runtime_query(
    State(state): State<CompatJavaState>,
    Json(payload): Json<AgentRuntimeQueryDto>,
) -> impl IntoResponse {
    let response = state
        .runtime
        .query_runtime_pattern(adapters::map_runtime_query(payload));
    Json(adapters::map_runtime_status(response))
}

pub(crate) async fn agent_query_running(
    State(state): State<CompatJavaState>,
    Json(payload): Json<LegacyAgentQueryDto>,
) -> impl IntoResponse {
    Json::<AgentQueryStatusDto>(adapters::map_agent_query_status(
        &state.runtime.runtime_entities(),
        payload.agents_id,
    ))
}

pub(crate) async fn sensing_agent_query_running(
    State(state): State<CompatJavaState>,
    Json(payload): Json<LegacyAgentQueryDto>,
) -> impl IntoResponse {
    Json::<SensingInfosDto>(adapters::map_sensing_query(
        &state.runtime.known_entities(),
        &state.runtime.recent_events(200).events,
        payload.agents_id,
    ))
}

pub(crate) async fn attach_agent_query_running(
    State(state): State<CompatJavaState>,
    Json(payload): Json<LegacyAgentQueryDto>,
) -> impl IntoResponse {
    Json::<AgentAttachParentInfosDto>(adapters::map_attach_query(
        &state.runtime.known_entities(),
        payload.agents_id,
        payload.agent_labels,
    ))
}

pub(crate) async fn target_agent_query_running(
    State(state): State<CompatJavaState>,
    Json(payload): Json<TargetQueryDto>,
) -> impl IntoResponse {
    Json::<TargetInfosDto>(adapters::map_target_query(
        &state.runtime.known_entities(),
        &state.runtime.handle_agent_assignments(),
        payload.targets_id,
    ))
}

pub(crate) async fn events_page_query(
    State(state): State<CompatJavaState>,
    Json(payload): Json<EventsPageDto>,
) -> impl IntoResponse {
    let page_size = payload.page_size();
    Json::<EventsPageQueryReturnDto>(adapters::map_events_page_query(
        state
            .runtime
            .recent_events(payload.page_num.saturating_mul(page_size)),
        payload.page_num,
        page_size,
    ))
}

pub(crate) async fn flight_query(
    State(state): State<CompatJavaState>,
    Json(payload): Json<FlightQueryDto>,
) -> impl IntoResponse {
    Json::<FlightQueryReturnDto>(adapters::map_flight_query(
        &state.runtime.known_entities(),
        payload.flights_id,
    ))
}

pub(crate) async fn flight_review_query(
    State(state): State<CompatJavaState>,
    Json(payload): Json<FlightQueryDto>,
) -> impl IntoResponse {
    Json::<FlightReviewQueryReturnDto>(adapters::map_flight_review_query(
        &state.runtime.known_entities(),
        payload.flights_id,
    ))
}

pub(crate) async fn formations_query(
    State(state): State<CompatJavaState>,
    Json(payload): Json<GaeactorFormationDto>,
) -> impl IntoResponse {
    Json::<FormationsListDto>(adapters::map_formations_query(
        &state.runtime.formations(),
        payload.formationsigs,
    ))
}

pub(crate) async fn agent_formations_query(
    State(state): State<CompatJavaState>,
    Json(payload): Json<LegacyAgentQueryDto>,
) -> impl IntoResponse {
    Json::<AgentFormationsDto>(adapters::map_agent_formations_query(
        &state.runtime.formations(),
        payload.agents_id,
    ))
}

pub(crate) async fn formations_agents_query(
    State(state): State<CompatJavaState>,
    Json(payload): Json<GaeactorFormationDto>,
) -> impl IntoResponse {
    Json::<FormationAgentsQueryReturnDto>(adapters::map_formations_agents_query(
        &state.runtime.formations(),
        payload.formationsigs,
    ))
}

pub(crate) async fn get_edge_infos(State(state): State<CompatJavaState>) -> impl IntoResponse {
    Json::<EdgeInfosDto>(adapters::map_edge_infos(
        &state.runtime.known_entities(),
        &state.runtime.recent_events(200).events,
        &state.runtime.handle_agent_assignments(),
    ))
}

pub(crate) async fn sensing_media_query(
    State(state): State<CompatJavaState>,
    Json(payload): Json<SensingMediaQueryStatusDto>,
) -> impl IntoResponse {
    Json::<SeningMediaQueryStatusReturnDto>(adapters::map_sensing_media_query(
        &state.runtime.known_entities(),
        payload.sening_media_ids,
    ))
}

pub(crate) async fn edge_infos_query(
    State(state): State<CompatJavaState>,
    Json(payload): Json<EdgeInfosQueryDto>,
) -> impl IntoResponse {
    let edge_infos = adapters::map_edge_infos(
        &state.runtime.known_entities(),
        &state.runtime.recent_events(200).events,
        &state.runtime.handle_agent_assignments(),
    );
    Json::<EdgeInfosQueryReturnDto>(adapters::map_edge_infos_query(
        &edge_infos,
        payload.agentstart,
        payload.querytype,
    ))
}

pub(crate) async fn agent_to_agent_path_query(
    State(state): State<CompatJavaState>,
    Json(payload): Json<EdgeInfosPathQueryDto>,
) -> impl IntoResponse {
    let edge_infos = adapters::map_edge_infos(
        &state.runtime.known_entities(),
        &state.runtime.recent_events(200).events,
        &state.runtime.handle_agent_assignments(),
    );
    Json::<EdgeInfosPathQueryReturnDto>(adapters::map_edge_infos_path_query(
        &edge_infos,
        payload.agentstart,
        payload.agentend,
    ))
}

pub(crate) async fn request_agent_sensingmedia_info(
    State(state): State<CompatJavaState>,
    Json(payload): Json<AgentSensingmediaInfoDto>,
) -> impl IntoResponse {
    Json::<AgentSensingmediaReturnDto>(adapters::map_agent_sensingmedia_info(
        state.runtime.agent_sensingmedia_info(
            payload.agent_id,
            payload.sensingmedia_id,
            payload.request_code,
            payload.request_res,
        ),
    ))
}

pub(crate) async fn check_route_path(Json(payload): Json<GeoDataDto>) -> impl IntoResponse {
    Json::<GeoJsonReturnDto>(adapters::map_check_route_path(payload))
}

pub(crate) async fn check_action_script(Json(payload): Json<ActionScriptDto>) -> impl IntoResponse {
    Json::<ActionScriptReturnDto>(adapters::map_action_script_check(payload))
}

pub(crate) async fn check_ooda_script(Json(payload): Json<OodaScriptDto>) -> impl IntoResponse {
    Json::<OodaScriptReturnDto>(adapters::map_ooda_script_check(payload))
}

pub(crate) async fn get_group_status(State(state): State<CompatJavaState>) -> impl IntoResponse {
    Json(StatusDto {
        status: state.runtime.backend_status(),
    })
}

pub(crate) async fn get_running_speed(State(state): State<CompatJavaState>) -> impl IntoResponse {
    let progress = state.runtime.runtime_progress_state();
    Json::<RunningSpeedDto>(adapters::map_running_speed_snapshot(
        state.runtime.runtime_speed_value(),
        progress.ctrlparam,
        progress.ctrltype,
    ))
}

pub(crate) async fn get_events_num(State(state): State<CompatJavaState>) -> impl IntoResponse {
    Json::<EventsNumDto>(adapters::map_events_num(state.runtime.total_event_count()))
}

pub(crate) async fn get_agent_action_metrics(
    State(state): State<CompatJavaState>,
) -> impl IntoResponse {
    let events = state
        .runtime
        .recent_events(state.runtime.total_event_count());
    Json::<AgentActionMetricsDto>(adapters::map_action_metrics(
        state.runtime.runtime_snapshot(),
        &events.events,
    ))
}

pub(crate) async fn get_attach_agents(State(state): State<CompatJavaState>) -> impl IntoResponse {
    Json::<AttachAgentsDto>(adapters::map_attach_agents(&state.runtime.known_entities()))
}

pub(crate) async fn get_formations(State(state): State<CompatJavaState>) -> impl IntoResponse {
    Json::<FormationsListDto>(adapters::map_formations_query(
        &state.runtime.formations(),
        Vec::new(),
    ))
}

pub(crate) async fn get_agents_dt(State(state): State<CompatJavaState>) -> impl IntoResponse {
    Json::<AgentsDtDto>(adapters::map_agents_dt_response(state.runtime.agents_dt()))
}

pub(crate) async fn get_script_version(State(state): State<CompatJavaState>) -> impl IntoResponse {
    Json::<ScriptVersionDto>(adapters::map_script_version(
        state.runtime.script_version_code(),
    ))
}

pub(crate) async fn get_script_content(
    State(state): State<CompatJavaState>,
    Query(payload): Query<ScriptContentQueryDto>,
) -> impl IntoResponse {
    Json::<ScriptContentResponseDto>(build_script_content_response(&state, payload))
}

pub(crate) async fn get_script_content_post(
    State(state): State<CompatJavaState>,
    Json(payload): Json<ScriptContentQueryDto>,
) -> impl IntoResponse {
    Json::<ScriptContentResponseDto>(build_script_content_response(&state, payload))
}

pub(crate) async fn agent_loaded_instances(
    State(state): State<CompatJavaState>,
) -> impl IntoResponse {
    Json::<AgentsLoadedInstancesDto>(adapters::map_loaded_instances(
        &state.runtime.runtime_pattern_commands(),
    ))
}

pub(crate) async fn loaded_experiment_configs(
    State(state): State<CompatJavaState>,
) -> impl IntoResponse {
    Json::<LoadedExperimentConfigsDto>(adapters::map_loaded_experiment_configs(
        state.runtime.latest_experiment_config(),
    ))
}

pub(crate) async fn pattern_agents_loaded_instances(
    State(state): State<CompatJavaState>,
) -> impl IntoResponse {
    Json::<PatternAgentsLoadedInstancesDto>(adapters::map_pattern_loaded_instances(
        &state.runtime.runtime_pattern_commands(),
    ))
}

pub(crate) async fn agent_loaded_infos(State(state): State<CompatJavaState>) -> impl IntoResponse {
    Json::<AgentsLoadedInfosDto>(adapters::map_agent_loaded_infos(
        state.runtime.active_experiment(),
        state.runtime.latest_experiment_config(),
        &state.runtime.runtime_pattern_commands(),
        &state.runtime.design_entities(),
    ))
}

pub(crate) async fn get_record_ctrl(State(state): State<CompatJavaState>) -> impl IntoResponse {
    Json(RecordCtrlDto {
        ctrl: state.runtime.record_enabled(),
    })
}

pub(crate) async fn get_prg_ctrl(State(state): State<CompatJavaState>) -> impl IntoResponse {
    Json::<SimulationCtrlReturnDto>(adapters::map_control_state(
        state.runtime.runtime_progress_state(),
    ))
}

pub(crate) async fn get_process_ctrl(State(state): State<CompatJavaState>) -> impl IntoResponse {
    Json::<SimulationCtrlReturnDto>(adapters::map_control_state(
        state.runtime.runtime_process_state(),
    ))
}

pub(crate) async fn get_review_prg_ctrl(State(state): State<CompatJavaState>) -> impl IntoResponse {
    Json::<SimulationCtrlReturnDto>(adapters::map_control_state(
        state.runtime.review_progress_state(),
    ))
}

pub(crate) async fn get_review_process_ctrl(
    State(state): State<CompatJavaState>,
) -> impl IntoResponse {
    Json::<SimulationCtrlReturnDto>(adapters::map_control_state(
        state.runtime.review_process_state(),
    ))
}

pub(crate) async fn get_sim_param_ctrl(State(state): State<CompatJavaState>) -> impl IntoResponse {
    Json::<SimparamDto>(adapters::map_review_param_snapshot(
        state.runtime.runtime_param_snapshot(),
    ))
}

pub(crate) async fn get_sim_review_param_ctrl(
    State(state): State<CompatJavaState>,
) -> impl IntoResponse {
    Json::<SimparamDto>(adapters::map_review_param_snapshot(
        state.runtime.review_param_snapshot(),
    ))
}

pub(crate) async fn get_simulation_review_range(
    State(state): State<CompatJavaState>,
) -> impl IntoResponse {
    Json::<SimulationReviewRangeDto>(adapters::map_review_range_snapshot(
        state.runtime.review_range_snapshot(),
    ))
}

pub(crate) async fn get_simulation_range(
    State(state): State<CompatJavaState>,
) -> impl IntoResponse {
    Json::<SimulationRangeDto>(adapters::map_simulation_range_snapshot(
        state.runtime.simulation_range_snapshot(),
    ))
}

pub(crate) async fn get_runtime_snapshot(
    State(state): State<CompatJavaState>,
) -> impl IntoResponse {
    Json::<RuntimeSnapshotDto>(adapters::map_runtime_snapshot(
        state.runtime.runtime_snapshot(),
    ))
}

pub(crate) async fn get_recent_events(
    State(state): State<CompatJavaState>,
    Query(query): Query<HistoryQueryDto>,
) -> impl IntoResponse {
    Json::<EventWindowDto>(adapters::map_event_window(
        state.runtime.recent_events(query.limit),
    ))
}

pub(crate) async fn get_replay_snapshot(
    State(state): State<CompatJavaState>,
    Query(query): Query<HistoryQueryDto>,
) -> impl IntoResponse {
    Json::<ReplayWindowDto>(adapters::map_replay_window(
        state.runtime.replay_window(query.limit),
    ))
}

pub(crate) async fn get_sim_review(State(state): State<CompatJavaState>) -> impl IntoResponse {
    let reviewdatas = state
        .runtime
        .review_list()
        .into_iter()
        .map(|item| ReviewSummaryDto {
            simid: item.simid,
            i_time_stamp_start: item.i_time_stamp_start,
        })
        .collect();
    Json(ReviewListDto { reviewdatas })
}

pub(crate) async fn get_log_dir(State(state): State<CompatJavaState>) -> impl IntoResponse {
    let info = state.runtime.log_dir();
    Json(LogDirDto {
        log_dir: info.log_dir,
        debug_dir: info.debug_dir,
    })
}

pub(crate) async fn get_system_evaluate_result(
    State(state): State<CompatJavaState>,
) -> impl IntoResponse {
    let result = state.runtime.evaluation_result();
    Json(ConsensusParamDto {
        consensus_params: result.consensus_params,
        timestamp: result.timestamp,
    })
}

fn build_script_content_response(
    state: &CompatJavaState,
    payload: ScriptContentQueryDto,
) -> ScriptContentResponseDto {
    let agent_id = payload.agent_id.trim().to_string();
    let script_type = payload.script_type.and_then(|value| {
        let trimmed = value.trim();
        if trimmed.is_empty() {
            None
        } else {
            Some(trimmed.to_string())
        }
    });
    let scripts = if agent_id.is_empty() {
        Default::default()
    } else {
        state.runtime.script_contents_for_agent(&agent_id)
    };

    adapters::map_script_content_response(agent_id, script_type, scripts)
}
