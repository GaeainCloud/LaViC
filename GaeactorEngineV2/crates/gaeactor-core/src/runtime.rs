use std::collections::BTreeMap;

use serde::{Deserialize, Serialize};
use serde_json::Value;

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentRuntimeState {
    pub agent_runtime_id: String,
    pub agents_id: Vec<String>,
    pub operate_status: String,
    pub operate_error: Option<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct AgentPatternStatus {
    pub agent_runtime: Vec<AgentRuntimeState>,
    pub socket_url: Option<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq, Eq)]
#[serde(rename_all = "camelCase")]
pub struct SceneSnapshot {
    pub scene_id: String,
    pub description: String,
    pub coordinate_reference: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq, Eq)]
#[serde(rename_all = "camelCase")]
pub struct UnitPolicySnapshot {
    pub distance_unit: String,
    pub angle_unit: String,
    pub velocity_unit: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq, Eq)]
#[serde(rename_all = "camelCase")]
pub struct UnsupportedScriptSnapshot {
    pub script_id: Option<String>,
    pub agent_id: Option<String>,
    pub agent_key: Option<String>,
    pub keyword: Option<String>,
    pub script_type: String,
    pub reason: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq, Eq)]
#[serde(rename_all = "camelCase")]
pub struct ScriptCoverageSnapshot {
    pub total: usize,
    pub action_total: usize,
    pub ooda_total: usize,
    pub doctrine_action_total: usize,
    pub supported: usize,
    pub unsupported: usize,
    pub unsupported_items: Vec<UnsupportedScriptSnapshot>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq, Eq)]
#[serde(rename_all = "camelCase")]
pub struct RuntimeSnapshot {
    pub status: String,
    pub simid: Option<String>,
    pub agent_count: usize,
    pub runtime_agent_count: usize,
    pub runtime_pattern_count: usize,
    pub timeline_count: usize,
    pub event_count: usize,
    pub transmission_count: usize,
    pub replay_frame_count: usize,
    pub entity_kinds: BTreeMap<String, usize>,
    pub runtime_entity_kinds: BTreeMap<String, usize>,
    pub plugin_template_count: usize,
    pub runtime_plugin_agent_count: usize,
    pub runtime_plugin_binding_count: usize,
    pub runtime_plugin_state_count: usize,
    pub action_template_count: usize,
    pub runtime_action_agent_count: usize,
    pub available_plugin_count: usize,
    pub available_plugin_kinds: BTreeMap<String, usize>,
    pub review_session_loaded: bool,
    pub scene_configured: bool,
    pub scene_definition: Option<SceneSnapshot>,
    pub unit_policy: Option<UnitPolicySnapshot>,
    pub has_experiment_config: bool,
    pub script_debug_enabled: bool,
    pub script_debug_agent_id: Option<String>,
    pub script_coverage: ScriptCoverageSnapshot,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq)]
#[serde(rename_all = "camelCase")]
pub struct SimulationEventRecord {
    pub event_id: String,
    pub event_type: String,
    pub simid: Option<String>,
    pub payload: Value,
    pub timestamp_ms: u64,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq)]
#[serde(rename_all = "camelCase")]
pub struct EventWindow {
    pub total_events: usize,
    pub events: Vec<SimulationEventRecord>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq)]
#[serde(rename_all = "camelCase")]
pub struct ReplayFrameRecord {
    pub frame_index: u64,
    pub channel: String,
    pub simid: Option<String>,
    pub payload: Value,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq)]
#[serde(rename_all = "camelCase")]
pub struct ReplayWindow {
    pub total_frames: usize,
    pub frames: Vec<ReplayFrameRecord>,
    pub review_session_loaded: bool,
    pub loaded_review_bytes: usize,
    pub control_count: usize,
    pub record_sig: Option<String>,
    pub last_ctrltype: Option<String>,
    pub last_ctrlparam: Option<String>,
    pub playback_state: String,
    pub current_frame_index: usize,
    pub playback_speed: f64,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq, Eq)]
pub struct ControlStateSnapshot {
    pub ctrltype: String,
    pub ctrlparam: String,
    pub ctrlparam_status: Option<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq)]
pub struct ReviewParamSnapshot {
    pub step_interval: i32,
    pub step_dt: f64,
    pub step_freq: f64,
    pub one_second_sim_step_second: f64,
    pub review_speed: f64,
    pub review_status: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq, Eq)]
pub struct ReviewRangeSnapshot {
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

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq, Eq)]
pub struct SimulationRangeSnapshot {
    pub timestamp_min: String,
    pub timestamp_max: String,
    pub timestamp_cur: String,
    pub time_min: String,
    pub time_max: String,
    pub time_cur: String,
    pub simname: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq, Eq)]
pub struct HandleAgentAssignment {
    pub handle_id: String,
    pub target_id: String,
    pub handleagents_id: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq, Eq)]
pub struct HandleAgentAssignmentResult {
    pub handle_id: String,
    pub target_id: String,
    pub status: bool,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq)]
pub struct FormationMemberSnapshot {
    pub agent_id: String,
    pub agent_offsetx: f64,
    pub agent_offsety: f64,
    pub agent_offsetz: f64,
    pub is_main_root: bool,
    pub member_level_path: String,
    pub member_index: i32,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq)]
pub struct FormationSnapshot {
    pub formation_sig: String,
    pub formation_code: String,
    pub formation_name: String,
    pub formation_name_i18n: String,
    pub formation_pattern: i32,
    pub formation_pattern_params: String,
    pub formation_members: Vec<FormationMemberSnapshot>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq)]
pub struct AgentTransSnapshot {
    pub agent_id: String,
    pub sensingmediamodsig: String,
    pub transswitch: bool,
    pub bset: bool,
    pub detected_target_ids: Vec<String>,
    pub curselect_target_id: Option<String>,
    pub statuserror: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq)]
pub struct AgentSensingCoordinateSnapshot {
    pub lng: f64,
    pub lat: f64,
    pub hgt: f64,
    pub ref_id: i32,
    pub loss: f64,
    pub gain: f64,
    pub powergained: f64,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq)]
pub struct AgentSensingMediaInfoSnapshot {
    pub agent_id: String,
    pub sensingmedia_id: String,
    pub request_code: i32,
    pub request_res: i32,
    pub sensor_center_lng: f64,
    pub sensor_center_lat: f64,
    pub sensor_center_hgt: f64,
    pub sensor_center_ref: i32,
    pub sensor_pitch: f64,
    pub sensor_azimuth: f64,
    pub res: i32,
    pub coordinate_freqs: Vec<AgentSensingCoordinateSnapshot>,
}
