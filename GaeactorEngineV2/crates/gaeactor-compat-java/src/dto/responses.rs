use serde::{Deserialize, Serialize};
use serde_json::Value;
use std::collections::BTreeMap;

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct StatusDto {
    pub status: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ReviewSummaryDto {
    pub simid: String,
    #[serde(rename = "iTimeStampStart")]
    pub i_time_stamp_start: i64,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ReviewListDto {
    pub reviewdatas: Vec<ReviewSummaryDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct LogDirDto {
    #[serde(rename = "logDir")]
    pub log_dir: String,
    #[serde(rename = "debugDir")]
    pub debug_dir: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ConsensusParamDto {
    #[serde(rename = "consensusParams")]
    pub consensus_params: Vec<Value>,
    pub timestamp: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentRuntimeDto {
    #[serde(rename = "agentRuntimeId")]
    pub agent_runtime_id: String,
    #[serde(rename = "agentsId")]
    pub agents_id: Vec<String>,
    #[serde(rename = "operateStatus")]
    pub operate_status: String,
    #[serde(rename = "operateError")]
    pub operate_error: Option<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentPatternStatusDto {
    #[serde(rename = "agentRuntime")]
    pub agent_runtime: Vec<AgentRuntimeDto>,
    #[serde(rename = "socketUrl")]
    pub socket_url: Option<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct SceneDefinitionDto {
    #[serde(rename = "sceneId")]
    pub scene_id: String,
    pub description: String,
    #[serde(rename = "coordinateReference")]
    pub coordinate_reference: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct UnitPolicyDto {
    #[serde(rename = "distanceUnit")]
    pub distance_unit: String,
    #[serde(rename = "angleUnit")]
    pub angle_unit: String,
    #[serde(rename = "velocityUnit")]
    pub velocity_unit: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct RuntimeSnapshotDto {
    pub status: String,
    pub simid: Option<String>,
    #[serde(rename = "agentCount")]
    pub agent_count: usize,
    #[serde(rename = "runtimeAgentCount")]
    pub runtime_agent_count: usize,
    #[serde(rename = "runtimePatternCount")]
    pub runtime_pattern_count: usize,
    #[serde(rename = "timelineCount")]
    pub timeline_count: usize,
    #[serde(rename = "eventCount")]
    pub event_count: usize,
    #[serde(rename = "transmissionCount")]
    pub transmission_count: usize,
    #[serde(rename = "replayFrameCount")]
    pub replay_frame_count: usize,
    #[serde(rename = "entityKinds")]
    pub entity_kinds: BTreeMap<String, usize>,
    #[serde(rename = "runtimeEntityKinds")]
    pub runtime_entity_kinds: BTreeMap<String, usize>,
    #[serde(rename = "pluginTemplateCount")]
    pub plugin_template_count: usize,
    #[serde(rename = "runtimePluginAgentCount")]
    pub runtime_plugin_agent_count: usize,
    #[serde(rename = "runtimePluginBindingCount")]
    pub runtime_plugin_binding_count: usize,
    #[serde(rename = "runtimePluginStateCount")]
    pub runtime_plugin_state_count: usize,
    #[serde(rename = "actionTemplateCount")]
    pub action_template_count: usize,
    #[serde(rename = "runtimeActionAgentCount")]
    pub runtime_action_agent_count: usize,
    #[serde(rename = "availablePluginCount")]
    pub available_plugin_count: usize,
    #[serde(rename = "availablePluginKinds")]
    pub available_plugin_kinds: BTreeMap<String, usize>,
    #[serde(rename = "reviewSessionLoaded")]
    pub review_session_loaded: bool,
    #[serde(rename = "sceneConfigured")]
    pub scene_configured: bool,
    #[serde(rename = "sceneDefinition")]
    pub scene_definition: Option<SceneDefinitionDto>,
    #[serde(rename = "unitPolicy")]
    pub unit_policy: Option<UnitPolicyDto>,
    #[serde(rename = "hasExperimentConfig")]
    pub has_experiment_config: bool,
    #[serde(rename = "scriptDebugEnabled")]
    pub script_debug_enabled: bool,
    #[serde(rename = "scriptDebugAgentId")]
    pub script_debug_agent_id: Option<String>,
    #[serde(rename = "scriptCoverage")]
    pub script_coverage: Value,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct SimulationEventDto {
    #[serde(rename = "eventId")]
    pub event_id: String,
    #[serde(rename = "eventType")]
    pub event_type: String,
    pub simid: Option<String>,
    pub payload: Value,
    #[serde(rename = "timestampMs")]
    pub timestamp_ms: u64,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct EventWindowDto {
    #[serde(rename = "totalEvents")]
    pub total_events: usize,
    pub events: Vec<SimulationEventDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ReplayFrameDto {
    #[serde(rename = "frameIndex")]
    pub frame_index: u64,
    pub channel: String,
    pub simid: Option<String>,
    pub payload: Value,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ReplayWindowDto {
    #[serde(rename = "totalFrames")]
    pub total_frames: usize,
    pub frames: Vec<ReplayFrameDto>,
    #[serde(rename = "reviewSessionLoaded")]
    pub review_session_loaded: bool,
    #[serde(rename = "loadedReviewBytes")]
    pub loaded_review_bytes: usize,
    #[serde(rename = "controlCount")]
    pub control_count: usize,
    #[serde(rename = "recordSig")]
    pub record_sig: Option<String>,
    #[serde(rename = "lastCtrltype")]
    pub last_ctrltype: Option<String>,
    #[serde(rename = "lastCtrlparam")]
    pub last_ctrlparam: Option<String>,
    #[serde(rename = "playbackState")]
    pub playback_state: String,
    #[serde(rename = "currentFrameIndex")]
    pub current_frame_index: usize,
    #[serde(rename = "playbackSpeed")]
    pub playback_speed: f64,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct SimulationCtrlReturnDto {
    pub ctrltype: String,
    pub ctrlparam: String,
    pub ctrlparam_status: Option<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct SimparamDto {
    pub step_interval: i32,
    pub step_dt: f64,
    pub step_freq: f64,
    pub one_second_sim_step_second: f64,
    pub review_speed: f64,
    pub review_status: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct SimulationReviewRangeDto {
    pub timestamp_min: String,
    pub timestamp_max: String,
    pub time_min: String,
    pub time_max: String,
    pub timestamp_review_min: String,
    pub time_review_min: String,
    pub timestamp_review_max: String,
    pub time_review_max: String,
    pub timestamp_review_cur: String,
    pub time_review_cur: String,
    pub simname: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct SimulationRangeDto {
    pub timestamp_min: String,
    pub timestamp_max: String,
    pub timestamp_cur: String,
    pub time_min: String,
    pub time_max: String,
    pub time_cur: String,
    pub simname: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentSensingMediaStatusDto {
    #[serde(rename = "sensingMediaId")]
    pub sensing_media_id: String,
    #[serde(rename = "sensingMediaFieldId")]
    pub sensing_media_field_id: String,
    #[serde(rename = "sensingMediaFieldKey")]
    pub sensing_media_field_key: String,
    #[serde(rename = "sensingMediaModsig")]
    pub sensing_media_modsig: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentStatusDto {
    #[serde(rename = "agentId")]
    pub agent_id: String,
    #[serde(rename = "agentKey")]
    pub agent_key: String,
    #[serde(rename = "agentStatus")]
    pub agent_status: String,
    #[serde(rename = "agentError")]
    pub agent_error: Option<String>,
    #[serde(rename = "agentsSeningMediasStatus")]
    pub agents_sening_medias_status: Vec<AgentSensingMediaStatusDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentQueryStatusDto {
    #[serde(rename = "agentsStatus")]
    pub agents_status: Vec<AgentStatusDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct SensingModsigDto {
    pub modsig: String,
    pub bidmodsighkey: String,
    pub aidinfos: Vec<Value>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct SensingInfoDto {
    pub bid: String,
    pub modsigaids: Vec<SensingModsigDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct SensingInfosDto {
    #[serde(rename = "sensingInfos")]
    pub sensing_infos: Vec<SensingInfoDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentAttachInfoDto {
    pub agentlabel: String,
    pub attachagentids: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentAttachParentInfoDto {
    pub parentagentid: String,
    pub agentattachinfos: Vec<AgentAttachInfoDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentAttachParentInfosDto {
    pub parentagentattachinfos: Vec<AgentAttachParentInfoDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct TargetModsigInfoDto {
    pub modsigid: String,
    pub modsighandle: Value,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct TargetInfoDto {
    #[serde(rename = "targetId")]
    pub target_id: String,
    pub targetmodsighandles: Vec<TargetModsigInfoDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct TargetInfosDto {
    #[serde(rename = "targetInfos")]
    pub target_infos: Vec<TargetInfoDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct HandleAgentsItemReturnDto {
    #[serde(rename = "handleId")]
    pub handle_id: String,
    #[serde(rename = "targetId")]
    pub target_id: String,
    pub status: bool,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct HandleAgentsReturnDto {
    pub handleagentids: Vec<HandleAgentsItemReturnDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct EventsPageQueryReturnDto {
    pub timelines: Vec<Value>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct FlightInfoDto {
    pub flightid: String,
    pub target_parkingpoint: String,
    pub target_runway: String,
    pub alloc_parkingpoint: String,
    pub alloc_runway: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct FlightQueryReturnDto {
    #[serde(rename = "flightInfos")]
    pub flight_infos: Vec<FlightInfoDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct FlightReviewInfoDto {
    pub flightid: String,
    pub target_parkingpoint: String,
    pub target_runway: String,
    pub alloc_parkingpoint: String,
    pub alloc_runway: String,
    pub date: String,
    #[serde(rename = "filghtNumber")]
    pub filght_number: String,
    #[serde(rename = "depArrFlag")]
    pub dep_arr_flag: String,
    #[serde(rename = "planeNum")]
    pub plane_num: String,
    #[serde(rename = "planeType")]
    pub plane_type: String,
    #[serde(rename = "flightClass")]
    pub flight_class: String,
    #[serde(rename = "flightLeg")]
    pub flight_leg: String,
    #[serde(rename = "flightStartPlace")]
    pub flight_start_place: String,
    #[serde(rename = "flightEndPlace")]
    pub flight_end_place: String,
    #[serde(rename = "planDateTimeTakeOff")]
    pub plan_date_time_take_off: String,
    #[serde(rename = "planDateTimeLanding")]
    pub plan_date_time_landing: String,
    pub seat: String,
    pub terminal: String,
    pub runway: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct FlightReviewQueryReturnDto {
    #[serde(rename = "flightInfos")]
    pub flight_infos: Vec<FlightReviewInfoDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct FormationsListDto {
    pub formations: Vec<FormationItemDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct FormationMemberDto {
    #[serde(rename = "agentId")]
    pub agent_id: String,
    #[serde(rename = "agentOffsetx")]
    pub agent_offsetx: f64,
    #[serde(rename = "agentOffsety")]
    pub agent_offsety: f64,
    #[serde(rename = "agentOffsetz")]
    pub agent_offsetz: f64,
    #[serde(rename = "isMainRoot")]
    pub is_main_root: bool,
    #[serde(rename = "memberLevelPath")]
    pub member_level_path: String,
    #[serde(rename = "memberIndex")]
    pub member_index: i32,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct FormationItemDto {
    #[serde(rename = "formationSig")]
    pub formation_sig: String,
    #[serde(rename = "formationCode")]
    pub formation_code: String,
    #[serde(rename = "formationName")]
    pub formation_name: String,
    #[serde(rename = "formationNameI18n")]
    pub formation_name_i18n: String,
    #[serde(rename = "formationPattern")]
    pub formation_pattern: i32,
    #[serde(rename = "formationPatternParams")]
    pub formation_pattern_params: String,
    #[serde(rename = "formationMembers")]
    pub formation_members: Vec<FormationMemberDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentFormationItemDto {
    pub agentid: String,
    pub formation: FormationItemDto,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentFormationsDto {
    pub agentsformations: Vec<AgentFormationItemDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct FormationAgentsItemDto {
    pub formationqueryinfo: String,
    pub formationquerytype: String,
    pub agents: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct FormationAgentsQueryReturnDto {
    pub formationsagents: Vec<FormationAgentsItemDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct EdgeInfosNodeDto {
    #[serde(rename = "nodeSig")]
    pub node_sig: String,
    #[serde(rename = "nodeCanRelay")]
    pub node_can_relay: bool,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct EdgeInfosEdgeParamDto {
    pub modsig: Vec<String>,
    pub snr: Vec<f64>,
    pub sinr: Vec<f64>,
    pub bandwidth: Vec<f64>,
    pub vardefs: Vec<Vec<Value>>,
    pub varpools: Vec<Vec<Value>>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct EdgeInfosEdgeDto {
    pub n1: String,
    pub n2: String,
    #[serde(rename = "linkStatus")]
    pub link_status: i32,
    pub positive: EdgeInfosEdgeParamDto,
    pub negative: EdgeInfosEdgeParamDto,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct EdgeInfosDto {
    pub nodes: Vec<EdgeInfosNodeDto>,
    pub edges: Vec<EdgeInfosEdgeDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct EdgeInfosQueryReturnDto {
    pub agentstart: String,
    pub querytype: String,
    pub results: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct EdgeInfosPathQueryReturnDto {
    pub agentstart: String,
    pub agentend: String,
    pub success: bool,
    #[serde(rename = "errorMessage")]
    pub error_message: String,
    pub result: f64,
    pub path: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentTransReturnDto {
    #[serde(rename = "agentId")]
    pub agent_id: String,
    pub sensingmediamodsig: String,
    pub transswitch: bool,
    pub bset: bool,
    #[serde(rename = "detectedTargetIds")]
    pub detected_target_ids: Vec<String>,
    #[serde(rename = "curselectTargetId")]
    pub curselect_target_id: String,
    pub statuserror: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentTransTargetReturnDto {
    #[serde(rename = "agentId")]
    pub agent_id: String,
    pub sensingmediamodsig: String,
    pub selecttargetid: String,
    #[serde(rename = "curselectTargetId")]
    pub curselect_target_id: String,
    pub statuserror: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct CoordinateFreqDto {
    pub lng: f64,
    pub lat: f64,
    pub hgt: f64,
    #[serde(rename = "ref")]
    pub ref_id: i32,
    pub loss: f64,
    pub gain: f64,
    pub powergained: f64,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentSensingmediaReturnDto {
    #[serde(rename = "agentId")]
    pub agent_id: String,
    #[serde(rename = "sensingmediaId")]
    pub sensingmedia_id: String,
    #[serde(rename = "requestCode")]
    pub request_code: i32,
    #[serde(rename = "requestRes")]
    pub request_res: i32,
    #[serde(rename = "sensorCenterLng")]
    pub sensor_center_lng: f64,
    #[serde(rename = "sensorCenterLat")]
    pub sensor_center_lat: f64,
    #[serde(rename = "sensorCenterHgt")]
    pub sensor_center_hgt: f64,
    #[serde(rename = "sensorCenterRef")]
    pub sensor_center_ref: i32,
    #[serde(rename = "sensorPitch")]
    pub sensor_pitch: f64,
    #[serde(rename = "sensorAzimuth")]
    pub sensor_azimuth: f64,
    pub res: i32,
    #[serde(rename = "coordinateFreqs")]
    pub coordinate_freqs: Vec<CoordinateFreqDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct SeningMediaQueryItemReturnDto {
    #[serde(rename = "seningMediaId")]
    pub sening_media_id: String,
    #[serde(rename = "agentId")]
    pub agent_id: String,
    #[serde(rename = "sensingMediaFieldId")]
    pub sensing_media_field_id: String,
    #[serde(rename = "sensingMediaFieldKey")]
    pub sensing_media_field_key: String,
    #[serde(rename = "sensingMediaModsig")]
    pub sensing_media_modsig: String,
    pub errorreason: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct SeningMediaQueryStatusReturnDto {
    #[serde(rename = "seningMediaQueryRet")]
    pub sening_media_query_ret: Vec<SeningMediaQueryItemReturnDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct GeoJsonAgentRouteIdDto {
    pub agentid: String,
    pub routeid: i32,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct GeoJsonLinePropertiesDto {
    pub agentrouteid: GeoJsonAgentRouteIdDto,
    pub color: String,
    pub heightlimitdown: f64,
    pub heightlimitup: f64,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct GeoJsonLineGeometryDto {
    pub r#type: String,
    pub coordinates: Vec<Vec<f64>>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct GeoJsonLineFeatureDto {
    pub r#type: String,
    pub properties: GeoJsonLinePropertiesDto,
    pub geometry: GeoJsonLineGeometryDto,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct GeoJsonRoutesDto {
    pub r#type: String,
    pub resolution: i32,
    pub features: Vec<GeoJsonLineFeatureDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct GeoJsonPointPropertiesDto {
    pub pointid: i32,
    pub height: f64,
    pub color: String,
    pub agentrouteids: Vec<GeoJsonAgentRouteIdDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct GeoJsonPointGeometryDto {
    pub r#type: String,
    pub coordinates: Vec<f64>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct GeoJsonPointFeatureDto {
    pub r#type: String,
    pub properties: GeoJsonPointPropertiesDto,
    pub geometry: GeoJsonPointGeometryDto,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct GeoJsonPointsDto {
    pub r#type: String,
    pub resolution: i32,
    pub features: Vec<GeoJsonPointFeatureDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct GeoJsonReturnDto {
    pub routes: GeoJsonRoutesDto,
    pub points: GeoJsonPointsDto,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ActionScriptEchoDto {
    #[serde(rename = "axnScript")]
    pub axn_script: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ActionScriptReturnDto {
    pub script: ActionScriptEchoDto,
    pub checkstatus: bool,
    pub errors: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct OodaScriptEchoDto {
    #[serde(rename = "scriptId")]
    pub script_id: String,
    #[serde(rename = "scriptLang")]
    pub script_lang: Option<i32>,
    #[serde(rename = "oodaVersion")]
    pub ooda_version: Option<i32>,
    #[serde(rename = "oodaActivated")]
    pub ooda_activated: Option<bool>,
    #[serde(rename = "oodaUsageFilter")]
    pub ooda_usage_filter: Option<i32>,
    #[serde(rename = "oodaScript")]
    pub ooda_script: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct OodaScriptReturnDto {
    pub script: OodaScriptEchoDto,
    pub checkstatus: bool,
    pub errors: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct EventsNumDto {
    pub num: i32,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ScriptContentResponseDto {
    pub agent_id: String,
    pub scripts: BTreeMap<String, String>,
    #[serde(rename = "agentId")]
    pub legacy_agent_id: String,
    #[serde(rename = "scriptId")]
    pub script_id: Option<String>,
    #[serde(rename = "scriptActivated")]
    pub script_activated: bool,
    #[serde(rename = "scriptContent")]
    pub script_content: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ChildAgentDto {
    #[serde(rename = "childagentId")]
    pub childagent_id: String,
    #[serde(rename = "childName")]
    pub child_name: String,
    #[serde(rename = "childDesc")]
    pub child_desc: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AttachAgentDto {
    #[serde(rename = "parentagentId")]
    pub parentagent_id: String,
    #[serde(rename = "parentName")]
    pub parent_name: String,
    #[serde(rename = "parentDesc")]
    pub parent_desc: String,
    pub attachchilds: Vec<ChildAgentDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AttachAgentsDto {
    pub attachagents: Vec<AttachAgentDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentsLoadedInstancesDto {
    #[serde(rename = "agentsId")]
    pub agents_id: Vec<String>,
    #[serde(rename = "patternAgents")]
    pub pattern_agents: Vec<Value>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct LoadedExperimentConfigsDto {
    #[serde(rename = "experimentConfigs")]
    pub experiment_configs: Vec<Value>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct PatternAgentsItemDto {
    #[serde(rename = "agentId")]
    pub agent_id: String,
    #[serde(rename = "agentKey")]
    pub agent_key: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct PatternAgentsLoadedInstancesItemDto {
    #[serde(rename = "patternSig")]
    pub pattern_sig: String,
    pub agentitems: Vec<PatternAgentsItemDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct PatternAgentsLoadedInstancesDto {
    #[serde(rename = "patternAgents")]
    pub pattern_agents: Vec<PatternAgentsLoadedInstancesItemDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentsLoadedInfoDto {
    #[serde(rename = "agentId")]
    pub agent_id: String,
    #[serde(rename = "patternData")]
    pub pattern_data: Value,
    #[serde(rename = "agentData")]
    pub agent_data: Value,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentsLoadedInfosDto {
    #[serde(rename = "doeConfigSig")]
    pub doe_config_sig: String,
    #[serde(rename = "doeInstSignature")]
    pub doe_inst_signature: String,
    #[serde(rename = "agentsId")]
    pub agents_id: Vec<String>,
    pub loadedagents: Vec<AgentsLoadedInfoDto>,
    #[serde(rename = "experimentConfig")]
    pub experiment_config: Value,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentActionMetricsDto {
    #[serde(rename = "serviceUptimeMs")]
    pub service_uptime_ms: i64,
    #[serde(rename = "actionInputTotal")]
    pub action_input_total: i64,
    #[serde(rename = "actionProcessedTotal")]
    pub action_processed_total: i64,
    #[serde(rename = "actionOverwriteTotal")]
    pub action_overwrite_total: i64,
    #[serde(rename = "actionEstimatedDroppedTotal")]
    pub action_estimated_dropped_total: i64,
    #[serde(rename = "actionEstimatedInflightTotal")]
    pub action_estimated_inflight_total: i64,
    #[serde(rename = "actionPendingAgents")]
    pub action_pending_agents: i64,
    #[serde(rename = "actionCachedLatestAgents")]
    pub action_cached_latest_agents: i64,
    #[serde(rename = "actionInputAvgHz")]
    pub action_input_avg_hz: f64,
    #[serde(rename = "actionProcessedAvgHz")]
    pub action_processed_avg_hz: f64,
    #[serde(rename = "actionLastInputAgeMs")]
    pub action_last_input_age_ms: i64,
    #[serde(rename = "actionLastProcessedAgeMs")]
    pub action_last_processed_age_ms: i64,
    #[serde(rename = "processCtrlBusy")]
    pub process_ctrl_busy: bool,
    #[serde(rename = "envServiceConnected")]
    pub env_service_connected: bool,
    #[serde(rename = "envOverviewOk")]
    pub env_overview_ok: bool,
    #[serde(rename = "envErrorMessage")]
    pub env_error_message: String,
    #[serde(rename = "envWeatherCustomAreaCount")]
    pub env_weather_custom_area_count: i64,
    #[serde(rename = "envBuildingFeatureCount")]
    pub env_building_feature_count: i64,
    #[serde(rename = "envBuildingAreaCount")]
    pub env_building_area_count: i64,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ActionReturnDto {
    #[serde(rename = "agentAction")]
    pub agent_action: crate::dto::ActionDto,
    #[serde(rename = "axnStatus")]
    pub axn_status: String,
    #[serde(rename = "axnError")]
    pub axn_error: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentOperateReturnDto {
    #[serde(rename = "agentOperate")]
    pub agent_operate: crate::dto::AgentOperateDto,
    #[serde(rename = "operateStatus")]
    pub operate_status: String,
    #[serde(rename = "operateError")]
    pub operate_error: String,
}
