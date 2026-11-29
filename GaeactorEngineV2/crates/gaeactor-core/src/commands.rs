use serde::{Deserialize, Serialize};
use serde_json::Value;

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ExperimentCommand {
    pub doe_config_sig: String,
    pub doe_inst_signature: String,
    pub operate: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ExperimentDataCommand {
    pub data: Value,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct AgentBatch {
    pub agents: Vec<AgentSeed>,
}

impl AgentBatch {
    pub fn agent_count(&self) -> usize {
        self.agents.len()
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentSeed {
    pub entity_id: String,
    pub entity_kind: String,
    pub payload: Value,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct WeatherInput {
    pub area_id: String,
    pub model_json: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct BuildingInput {
    pub area_id: String,
    pub geo_json: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ProgressCommand {
    pub ctrltype: String,
    pub ctrlparam: String,
    pub simid: Option<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq, Eq)]
pub struct ScriptUpdateCommand {
    pub agent_id: String,
    pub script_type: String,
    pub content: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct PoiCommand {
    pub record_sig: Option<String>,
    pub poiname: Option<String>,
    pub poicmd: Option<String>,
    pub pattern_id: Option<String>,
    pub agent_id: Option<String>,
    pub parameters: Vec<PoiCommandParameter>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct PoiCommandParameter {
    pub axn_keyword: String,
    pub axn_vars: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct PoiCommandResult {
    pub processed: bool,
    pub target: String,
    pub target_id: Option<String>,
    pub actions_applied: usize,
    pub diagnostics: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct RuntimePatternCommand {
    pub pattern_sig: String,
    pub pattern_name: Option<String>,
    pub pattern_name_i18n: Option<String>,
    pub pattern_note: Option<String>,
    pub pattern_agents: Vec<RuntimePatternAgentCommand>,
    pub timelines: Vec<RuntimeTimelineCommand>,
    pub audit: Option<Value>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct RuntimePatternAgentCommand {
    pub agent_id: String,
    pub agent_inst_id: Option<String>,
    pub agent_entity_id: Option<String>,
    pub agent_key: Option<String>,
    pub instance_name: Option<String>,
    pub agent_label: Option<String>,
    pub asm_parent_path: Option<String>,
    pub azimuth: Option<f64>,
    pub speed0: Option<f64>,
    pub iffcode: Option<String>,
    pub cluster_codes: Vec<String>,
    pub waypoints_index_active: Option<i32>,
    pub ncycles: Option<i32>,
    pub waypoints_count: usize,
    pub payload: Value,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct RuntimeTimelineCommand {
    pub time_event_agent_id: String,
    pub time_event_agent_info: Option<Value>,
    pub time_event_count: usize,
    pub payload: Value,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct RuntimeQueryCommand {
    pub agent_runtime_ids: Vec<String>,
}
