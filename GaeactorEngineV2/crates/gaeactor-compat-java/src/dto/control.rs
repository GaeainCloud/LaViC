use serde::{Deserialize, Serialize};
use std::collections::BTreeMap;

use crate::dto::defaults::{default_prgctrl, default_processctrl, default_review};

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ProgressCtrlDto {
    pub ctrltype: String,
    pub ctrlparam: String,
    #[serde(default)]
    pub simid: Option<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct ActionDto {
    #[serde(rename = "agentId", default)]
    pub agent_id: String,
    #[serde(rename = "axnKeyword", default)]
    pub axn_keyword: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct AgentOperateDto {
    #[serde(rename = "agentId", default)]
    pub agent_id: String,
    #[serde(default)]
    pub operate: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct FormationsAgentsChangeItemDto {
    #[serde(default)]
    pub formationstr: String,
    #[serde(default)]
    pub formationcode: String,
    #[serde(default)]
    pub agentid: String,
    #[serde(default)]
    pub operate: String,
    #[serde(default)]
    pub benableautocreatefromation: bool,
    #[serde(default)]
    pub status: i32,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct FormationsAgentsChangeDto {
    #[serde(default)]
    pub formationagents: Vec<FormationsAgentsChangeItemDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct PoiCmdDto {
    #[serde(rename = "recordSig", default)]
    pub record_sig: Option<String>,
    #[serde(default)]
    pub poiname: Option<String>,
    #[serde(default)]
    pub poicmd: Option<String>,
    #[serde(rename = "patternId", default)]
    pub pattern_id: Option<String>,
    #[serde(rename = "agentId", default)]
    pub agent_id: Option<String>,
    #[serde(default)]
    pub parameters: Vec<PoiCmdParameterDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct PoiCmdParameterDto {
    #[serde(rename = "axnKeyword", default)]
    pub axn_keyword: Option<String>,
    #[serde(rename = "axnVars", default)]
    pub axn_vars: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ReviewDto {
    pub reviewdata: String,
    #[serde(default = "default_review")]
    pub operate: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct SimulationCtrlDto {
    #[serde(default = "default_processctrl")]
    pub ctrltype: String,
    pub ctrlparam: String,
    #[serde(default)]
    pub simid: Option<String>,
    #[serde(rename = "recordSig", default)]
    pub record_sig: Option<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct RecordCtrlDto {
    pub ctrl: bool,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct HandleAgentsDto {
    #[serde(rename = "recordSig", default)]
    pub record_sig: Option<String>,
    #[serde(default)]
    pub handleagentids: Vec<HandleAgentsItemDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct HandleAgentsItemDto {
    #[serde(rename = "handleId", default)]
    pub handle_id: String,
    #[serde(rename = "targetId", default)]
    pub target_id: String,
    #[serde(rename = "handleagentsId", default)]
    pub handleagents_id: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct AgentTransDto {
    #[serde(rename = "recordSig", default)]
    pub record_sig: Option<String>,
    #[serde(rename = "agentId", default)]
    pub agent_id: String,
    #[serde(default)]
    pub sensingmediamodsig: String,
    #[serde(default)]
    pub transswitch: bool,
    #[serde(default)]
    pub bset: bool,
    #[serde(default)]
    pub selecttargetid: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct PoiCmdRsaDto {
    #[serde(default)]
    pub payload: String,
    #[serde(rename = "keyPath", default)]
    pub key_path: String,
    #[serde(default)]
    pub padding: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct ActionScriptDto {
    #[serde(rename = "axnScript", default)]
    pub axn_script: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct OodaScriptDto {
    #[serde(rename = "scriptId", default)]
    pub script_id: String,
    #[serde(rename = "scriptLang", default)]
    pub script_lang: Option<i32>,
    #[serde(rename = "oodaVersion", default)]
    pub ooda_version: Option<i32>,
    #[serde(rename = "oodaActivated", default)]
    pub ooda_activated: Option<bool>,
    #[serde(rename = "oodaUsageFilter", default)]
    pub ooda_usage_filter: Option<i32>,
    #[serde(rename = "oodaScript", default)]
    pub ooda_script: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct RunningSpeedDto {
    #[serde(default)]
    pub speed: f64,
    #[serde(default)]
    pub stepinterval: String,
    #[serde(default)]
    pub ctrlparam: String,
    #[serde(default = "default_prgctrl")]
    pub ctrltype: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct AgentDtDto {
    #[serde(rename = "agentId", default)]
    pub agent_id: String,
    #[serde(rename = "type", default)]
    pub type_name: String,
    #[serde(default)]
    pub dt: f64,
    #[serde(default)]
    pub ncycles: i32,
    #[serde(default)]
    pub status: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct AgentsDtDto {
    #[serde(default)]
    pub agentsdt: Vec<AgentDtDto>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct ScriptVersionDto {
    #[serde(rename = "versionCode", default)]
    pub version_code: i32,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct ScriptContentDto {
    #[serde(rename = "agent_id", alias = "agentId", default)]
    pub agent_id: String,
    #[serde(
        rename = "script_type",
        alias = "scriptType",
        alias = "scriptId",
        default
    )]
    pub script_type: String,
    #[serde(default)]
    pub content: String,
    #[serde(rename = "script_activated", alias = "scriptActivated", default)]
    pub script_activated: Option<bool>,
    #[serde(rename = "script_content", alias = "scriptContent", default)]
    pub script_content: Vec<String>,
    #[serde(flatten, default)]
    pub extra: BTreeMap<String, serde_json::Value>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct ScriptDebugModeDto {
    #[serde(default)]
    pub enabled: Option<bool>,
    #[serde(rename = "agent_id", alias = "agentId", default)]
    pub agent_id: Option<String>,
    #[serde(
        rename = "script_debug_print_mode",
        alias = "scriptDebugPrintMode",
        default
    )]
    pub script_debug_print_mode: Option<i32>,
}
