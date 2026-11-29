mod control;
mod ingest;
mod query;
mod state;

use axum::{
    Router,
    routing::{get, post},
};
use gaeactor_runtime::SharedSimulationRuntime;

use state::CompatJavaState;

pub fn build_router(runtime: SharedSimulationRuntime) -> Router {
    let state = CompatJavaState { runtime };

    Router::new()
        .route("/ExperimentStart", post(ingest::experiment_start))
        .route("/ExperimentData", post(ingest::experiment_data))
        .route("/AgentData", post(ingest::agent_data))
        .route("/RuntimeData", post(ingest::runtime_data))
        .route("/AgentAction", post(control::agent_action))
        .route("/AgentOperate", post(control::agent_operate))
        .route("/FormationsAgentsSet", post(control::formations_agents_set))
        .route("/AgentQueryRunning", post(query::agent_query_running))
        .route("/AgentRuntimeQuery", post(query::agent_runtime_query))
        .route("/FormationsQuery", post(query::formations_query))
        .route("/AgentFormationsQuery", post(query::agent_formations_query))
        .route(
            "/FormationsAgentsQuery",
            post(query::formations_agents_query),
        )
        .route(
            "/SensingAgentQueryRunning",
            post(query::sensing_agent_query_running),
        )
        .route(
            "/AttachAgentQueryRunning",
            post(query::attach_agent_query_running),
        )
        .route(
            "/TargetAgentQueryRunning",
            post(query::target_agent_query_running),
        )
        .route("/setHandleAgents", post(control::set_handle_agents))
        .route("/AgentInfoTrans", post(control::agent_info_trans))
        .route(
            "/AgentInfoTransTarget",
            post(control::agent_info_trans_target),
        )
        .route("/DoctrinesConfig", post(ingest::doctrines_config))
        .route("/FormationsData", post(ingest::formations_data))
        .route("/InputWeatherCustom", post(ingest::input_weather_custom))
        .route("/InputBuildingCustom", post(ingest::input_building_custom))
        .route("/ExperimentConfig", post(ingest::experiment_config))
        .route("/RunningSpeed", post(control::running_speed))
        .route("/progressCtrl", post(control::progress_ctrl))
        .route("/recordCtrl", post(control::record_ctrl))
        .route("/setAgentsDt", post(control::set_agents_dt))
        .route("/setScriptVersion", post(control::set_script_version))
        .route("/updateScriptContent", post(control::update_script_content))
        .route("/setScriptDebugMode", post(control::set_script_debug_mode))
        .route("/SensingMediaQuery", post(query::sensing_media_query))
        .route("/EdgeInfosQuery", post(query::edge_infos_query))
        .route(
            "/AgentToAgentPathQuery",
            post(query::agent_to_agent_path_query),
        )
        .route("/checkRoutePath", post(query::check_route_path))
        .route("/AgentLoadedInstances", get(query::agent_loaded_instances))
        .route(
            "/LoadedExperimentConfigs",
            get(query::loaded_experiment_configs),
        )
        .route(
            "/PatternAgentsLoadedInstances",
            get(query::pattern_agents_loaded_instances),
        )
        .route("/AgentLoadedInfos", get(query::agent_loaded_infos))
        .route("/getRunningSpeed", get(query::get_running_speed))
        .route("/getEventsNum", get(query::get_events_num))
        .route(
            "/getAgentActionMetrics",
            get(query::get_agent_action_metrics),
        )
        .route("/getAttachAgents", get(query::get_attach_agents))
        .route("/getFormations", get(query::get_formations))
        .route("/getAgentsDt", get(query::get_agents_dt))
        .route("/getScriptVersion", get(query::get_script_version))
        .route(
            "/getScriptContent",
            get(query::get_script_content).post(query::get_script_content_post),
        )
        .route("/getSimulationRange", get(query::get_simulation_range))
        .route("/getEdgeInfos", get(query::get_edge_infos))
        .route("/getProcessCtrl", get(query::get_process_ctrl))
        .route("/getPrgCtrl", get(query::get_prg_ctrl))
        .route("/getSimParamCtrl", get(query::get_sim_param_ctrl))
        .route("/getRecordCtrl", get(query::get_record_ctrl))
        .route("/PoiCmd", post(control::poi_cmd))
        .route("/PoiCmdRSA", post(control::poi_cmd_rsa))
        .route(
            "/requestAgentSensingmediaInfo",
            post(query::request_agent_sensingmedia_info),
        )
        .route("/checkActionScript", post(query::check_action_script))
        .route("/checkOODAScript", post(query::check_ooda_script))
        .route("/simulationReview", post(control::simulation_review))
        .route("/progressReviewCtrl", post(control::progress_review_ctrl))
        .route("/getReviewPrgCtrl", get(query::get_review_prg_ctrl))
        .route("/getReviewProcessCtrl", get(query::get_review_process_ctrl))
        .route(
            "/getSimReviewParamCtrl",
            get(query::get_sim_review_param_ctrl),
        )
        .route(
            "/getSimulationReviewRange",
            get(query::get_simulation_review_range),
        )
        .route("/getGroupStatus", get(query::get_group_status))
        .route("/getRuntimeSnapshot", get(query::get_runtime_snapshot))
        .route("/getRecentEvents", get(query::get_recent_events))
        .route("/getReplaySnapshot", get(query::get_replay_snapshot))
        .route("/EventsPageQuery", post(query::events_page_query))
        .route("/FlightQuery", post(query::flight_query))
        .route("/FlightReviewQuery", post(query::flight_review_query))
        .route("/getsimreview", get(query::get_sim_review))
        .route("/getlogdir", get(query::get_log_dir))
        .route("/SystemEvaluatePlan", post(control::system_evaluate_plan))
        .route(
            "/getSystemEvaluateResult",
            get(query::get_system_evaluate_result),
        )
        .route("/healthz", get(control::healthz))
        .with_state(state)
}
