use std::collections::BTreeMap;

use serde::{Deserialize, Serialize};
use serde_json::Value;

#[derive(
    Debug, Clone, Copy, Serialize, Deserialize, PartialEq, Eq, PartialOrd, Ord, Hash, Default,
)]
#[serde(rename_all = "snake_case")]
pub enum PluginKind {
    #[default]
    Dynamics,
    PathPlanner,
    RuntimeScheduler,
    VarDecorator,
    Propagator,
    SensorCluster,
    CommCluster,
    CognitiveCluster,
    SensorFusion,
    GenericService,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct PluginDescriptor {
    pub id: String,
    pub name: String,
    pub version: String,
    pub kind: PluginKind,
    #[serde(default)]
    pub supports: Vec<String>,
    #[serde(default)]
    pub capabilities: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct PluginModeDescriptor {
    pub mode_index: i32,
    #[serde(default)]
    pub mode_name: Option<String>,
    #[serde(default)]
    pub mode_name_i18n: Option<String>,
    #[serde(default)]
    pub mode_keyword: Option<String>,
    #[serde(default)]
    pub mode_param_type: Option<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct PluginBinding {
    pub plugin_name: String,
    pub plugin_kind: PluginKind,
    #[serde(default)]
    pub plugin_keyword: Option<String>,
    #[serde(default)]
    pub is_default: bool,
    #[serde(default)]
    pub settings: Value,
    #[serde(default)]
    pub modes: Vec<PluginModeDescriptor>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct AgentPluginSet {
    pub entity_kind: String,
    #[serde(default)]
    pub bindings: Vec<PluginBinding>,
}

impl AgentPluginSet {
    pub fn binding_count(&self) -> usize {
        self.bindings.len()
    }

    pub fn default_bindings(&self) -> Vec<&PluginBinding> {
        let defaults: Vec<_> = self
            .bindings
            .iter()
            .filter(|binding| binding.is_default)
            .collect();
        if defaults.is_empty() {
            self.bindings.iter().collect()
        } else {
            defaults
        }
    }

    pub fn default_binding_entries(&self) -> Vec<(usize, &PluginBinding)> {
        let defaults: Vec<_> = self
            .bindings
            .iter()
            .enumerate()
            .filter(|(_, binding)| binding.is_default)
            .collect();
        if defaults.is_empty() {
            self.bindings.iter().enumerate().collect()
        } else {
            defaults
        }
    }

    pub fn by_kind(&self) -> BTreeMap<PluginKind, usize> {
        let mut counts = BTreeMap::new();
        for binding in &self.bindings {
            *counts.entry(binding.plugin_kind).or_insert(0) += 1;
        }
        counts
    }
}

pub fn binding_storage_key(binding: &PluginBinding, index: usize) -> String {
    if let Some(keyword) = binding.plugin_keyword.as_deref() {
        format!("{}::{keyword}", binding.plugin_name)
    } else {
        format!("{}::{index}", binding.plugin_name)
    }
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct PluginExecutionContext {
    #[serde(default)]
    pub sim_id: Option<String>,
    pub entity_id: String,
    pub entity_kind: String,
    pub delta_seconds: f64,
    pub timestamp_ms: i64,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct PluginCommand {
    #[serde(default)]
    pub plugin_name: Option<String>,
    #[serde(default)]
    pub mode_index: Option<i32>,
    #[serde(default)]
    pub mode_keyword: Option<String>,
    #[serde(default)]
    pub params: Value,
    #[serde(default)]
    pub force: bool,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct PluginExecutionResult {
    #[serde(default)]
    pub state: Value,
    #[serde(default)]
    pub emitted_events: Vec<Value>,
    #[serde(default)]
    pub diagnostics: Vec<String>,
}
