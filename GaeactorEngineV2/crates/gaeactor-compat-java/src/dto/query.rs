use std::collections::BTreeMap;

use serde::{Deserialize, Serialize};
use serde_json::Value;

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentRuntimeQueryDto {
    #[serde(rename = "agentRuntimeIds", default)]
    pub agent_runtime_ids: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct HistoryQueryDto {
    #[serde(default = "default_history_limit")]
    pub limit: usize,
}

impl Default for HistoryQueryDto {
    fn default() -> Self {
        Self {
            limit: default_history_limit(),
        }
    }
}

fn default_history_limit() -> usize {
    50
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct LegacyAgentQueryDto {
    #[serde(rename = "agentsId", default)]
    pub agents_id: Vec<String>,
    #[serde(rename = "agentLabels", default)]
    pub agent_labels: Vec<String>,
    #[serde(rename = "recordSig", default)]
    pub record_sig: Option<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct TargetQueryDto {
    #[serde(rename = "targetsId", default)]
    pub targets_id: Vec<String>,
    #[serde(rename = "recordSig", default)]
    pub record_sig: Option<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct EventsPageDto {
    #[serde(rename = "recordSig", default)]
    pub record_sig: Option<String>,
    #[serde(rename = "pageNum", default = "default_page_num")]
    pub page_num: usize,
    #[serde(rename = "eventPrePage", default)]
    pub event_pre_page: Option<usize>,
    #[serde(rename = "agentsPerPage", default)]
    pub agents_per_page: Option<usize>,
}

impl EventsPageDto {
    pub fn page_size(&self) -> usize {
        self.event_pre_page
            .or(self.agents_per_page)
            .unwrap_or(10)
            .max(1)
    }
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct FlightQueryDto {
    #[serde(rename = "recordSig", default)]
    pub record_sig: Option<String>,
    #[serde(rename = "flightsId", default)]
    pub flights_id: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct FormationQueryItemDto {
    #[serde(default)]
    pub formationqueryinfo: String,
    #[serde(default)]
    pub formationquerytype: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct GaeactorFormationDto {
    #[serde(rename = "recordSig", default)]
    pub record_sig: Option<String>,
    #[serde(default)]
    pub formationsigs: Vec<FormationQueryItemDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct EdgeInfosQueryDto {
    #[serde(default)]
    pub agentstart: String,
    #[serde(default)]
    pub querytype: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct EdgeInfosPathQueryDto {
    #[serde(default)]
    pub agentstart: String,
    #[serde(default)]
    pub agentend: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct AgentSensingmediaInfoDto {
    #[serde(rename = "agentId", default)]
    pub agent_id: String,
    #[serde(rename = "sensingmediaId", default)]
    pub sensingmedia_id: String,
    #[serde(rename = "requestCode", default)]
    pub request_code: i32,
    #[serde(rename = "requestRes", default)]
    pub request_res: i32,
    #[serde(rename = "recordSig", default)]
    pub record_sig: Option<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct SensingMediaQueryStatusDto {
    #[serde(rename = "seningMediaIds", default)]
    pub sening_media_ids: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct GeoAgentRouteIdDto {
    #[serde(default)]
    pub agentid: String,
    #[serde(default)]
    pub routeid: Option<i32>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct GeoLinePropertiesDto {
    #[serde(default)]
    pub agentrouteid: Option<GeoAgentRouteIdDto>,
    #[serde(default)]
    pub color: Option<String>,
    #[serde(default)]
    pub heightlimitdown: Option<f64>,
    #[serde(default)]
    pub heightlimitup: Option<f64>,
    #[serde(flatten, default)]
    pub extra: BTreeMap<String, Value>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct GeoLineGeometryDto {
    #[serde(default)]
    pub r#type: String,
    #[serde(default)]
    pub coordinates: Vec<Vec<f64>>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct GeoLineFeatureDto {
    #[serde(default)]
    pub r#type: String,
    #[serde(default)]
    pub properties: Option<GeoLinePropertiesDto>,
    #[serde(default)]
    pub geometry: GeoLineGeometryDto,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct GeoDataDto {
    #[serde(default)]
    pub r#type: String,
    #[serde(default)]
    pub resolution: Option<i32>,
    #[serde(default)]
    pub features: Vec<GeoLineFeatureDto>,
    #[serde(rename = "recordSig", default)]
    pub record_sig: Option<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct ScriptContentQueryDto {
    #[serde(rename = "agent_id", alias = "agentId", default)]
    pub agent_id: String,
    #[serde(
        rename = "script_type",
        alias = "scriptType",
        alias = "scriptId",
        default
    )]
    pub script_type: Option<String>,
}

fn default_page_num() -> usize {
    1
}
