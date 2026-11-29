use std::collections::BTreeMap;

use serde::{Deserialize, Deserializer, Serialize};
use serde_json::Value;

use crate::dto::defaults::default_append_to_run;

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ExperimentDto {
    #[serde(rename = "doeConfigSig")]
    pub doe_config_sig: String,
    #[serde(rename = "doeInstSignature")]
    pub doe_inst_signature: String,
    #[serde(default = "default_append_to_run")]
    pub operate: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct AgentListDto {
    #[serde(default)]
    pub agents: Vec<AgentInputDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct AgentInputDto {
    #[serde(rename = "agentId", default)]
    pub agent_id: Option<String>,
    #[serde(rename = "agentInstId", default)]
    pub agent_inst_id: Option<String>,
    #[serde(rename = "agentKey", default)]
    pub agent_key: Option<String>,
    #[serde(rename = "entitySignature", default)]
    pub entity_signature: Option<String>,
    #[serde(rename = "agentName", default)]
    pub agent_name: Option<String>,
    #[serde(rename = "agentNameI18n", default)]
    pub agent_name_i18n: Option<String>,
    #[serde(rename = "agentPath", default)]
    pub agent_path: Option<String>,
    #[serde(rename = "agentType", default)]
    pub agent_type: Option<String>,
    #[serde(default, deserialize_with = "null_default_vec")]
    pub waypoints: Vec<Value>,
    #[serde(default, deserialize_with = "null_default_vec")]
    pub subagents: Vec<Value>,
    #[serde(default, deserialize_with = "null_default_vec")]
    pub doctrines: Vec<Value>,
    #[serde(default)]
    pub audit: Option<Value>,
    #[serde(flatten, default)]
    pub extra: BTreeMap<String, Value>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct RuntimeDataDto {
    #[serde(rename = "patternSig")]
    pub pattern_sig: String,
    #[serde(rename = "patternName", default)]
    pub pattern_name: Option<String>,
    #[serde(rename = "patternNameI18n", default)]
    pub pattern_name_i18n: Option<String>,
    #[serde(rename = "patternNote", default)]
    pub pattern_note: Option<String>,
    #[serde(
        rename = "patternAgents",
        default,
        deserialize_with = "null_default_vec"
    )]
    pub pattern_agents: Vec<RuntimePatternAgentDto>,
    #[serde(default, deserialize_with = "null_default_vec")]
    pub timelines: Vec<RuntimeTimelineDto>,
    #[serde(default)]
    pub audit: Option<Value>,
    #[serde(flatten, default)]
    pub extra: BTreeMap<String, Value>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct RuntimePatternAgentDto {
    #[serde(rename = "agentId")]
    pub agent_id: String,
    #[serde(rename = "agentInstId", default)]
    pub agent_inst_id: Option<String>,
    #[serde(rename = "agentEntityId", default)]
    pub agent_entity_id: Option<String>,
    #[serde(rename = "agentKey", default)]
    pub agent_key: Option<String>,
    #[serde(rename = "instanceName", default)]
    pub instance_name: Option<String>,
    #[serde(rename = "agentLabel", default)]
    pub agent_label: Option<String>,
    #[serde(rename = "asmParentPath", default)]
    pub asm_parent_path: Option<String>,
    #[serde(default)]
    pub azimuth: Option<f64>,
    #[serde(default)]
    pub speed0: Option<f64>,
    #[serde(default)]
    pub iffcode: Option<String>,
    #[serde(
        rename = "clusterCodes",
        default,
        deserialize_with = "null_default_string_vec"
    )]
    pub cluster_codes: Vec<String>,
    #[serde(rename = "waypointsIndexActive", default)]
    pub waypoints_index_active: Option<i32>,
    #[serde(default)]
    pub ncycles: Option<i32>,
    #[serde(default, deserialize_with = "null_default_vec")]
    pub waypoints: Vec<Value>,
    #[serde(flatten, default)]
    pub extra: BTreeMap<String, Value>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct RuntimeTimelineDto {
    #[serde(rename = "timeEventAgentId", default)]
    pub time_event_agent_id: Option<String>,
    #[serde(rename = "timeEventAgentInfo", default)]
    pub time_event_agent_info: Option<Value>,
    #[serde(rename = "timeEvents", default, deserialize_with = "null_default_vec")]
    pub time_events: Vec<Value>,
    #[serde(flatten, default)]
    pub extra: BTreeMap<String, Value>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct GaeactorWeatherDto {
    #[serde(rename = "areaId")]
    pub area_id: String,
    #[serde(rename = "modelJson")]
    pub model_json: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct GaeactorBuildDto {
    #[serde(rename = "areaId")]
    pub area_id: String,
    #[serde(rename = "geoJson")]
    pub geo_json: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct ExperimentDataDto {
    #[serde(default)]
    pub data: Value,
}

fn null_default_vec<'de, D, T>(deserializer: D) -> Result<Vec<T>, D::Error>
where
    D: Deserializer<'de>,
    T: Deserialize<'de>,
{
    Ok(Option::<Vec<T>>::deserialize(deserializer)?.unwrap_or_default())
}

fn null_default_string_vec<'de, D>(deserializer: D) -> Result<Vec<String>, D::Error>
where
    D: Deserializer<'de>,
{
    let values = Option::<Vec<Value>>::deserialize(deserializer)?.unwrap_or_default();
    Ok(values
        .into_iter()
        .filter_map(|value| match value {
            Value::String(text) => Some(text),
            Value::Number(number) => Some(number.to_string()),
            Value::Bool(flag) => Some(flag.to_string()),
            _ => None,
        })
        .collect())
}
