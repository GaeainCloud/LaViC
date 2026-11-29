use std::{
    collections::BTreeMap,
    time::{SystemTime, UNIX_EPOCH},
};

use gaeactor_dynamics::DynamicsHost;
use gaeactor_model_sdk::{AgentPluginSet, PluginKind};
use serde_json::Value;

use crate::action_template::ActionTemplate;

pub(crate) fn total_plugin_binding_count(catalog: &BTreeMap<String, AgentPluginSet>) -> usize {
    catalog.values().map(AgentPluginSet::binding_count).sum()
}

pub(crate) fn total_runtime_plugin_state_count(
    runtime_plugin_states: &BTreeMap<String, BTreeMap<String, Value>>,
) -> usize {
    runtime_plugin_states.values().map(BTreeMap::len).sum()
}

pub(crate) fn total_action_template_count(
    catalog: &BTreeMap<String, BTreeMap<String, ActionTemplate>>,
) -> usize {
    catalog.values().map(BTreeMap::len).sum()
}

pub(crate) fn available_plugin_kind_counts(
    dynamics_host: &DynamicsHost,
) -> BTreeMap<String, usize> {
    let mut counts = BTreeMap::new();
    for descriptor in dynamics_host.descriptors() {
        *counts
            .entry(plugin_kind_label(descriptor.kind).to_string())
            .or_insert(0) += 1;
    }
    counts
}

pub(crate) fn plugin_kind_label(kind: PluginKind) -> &'static str {
    match kind {
        PluginKind::Dynamics => "dynamics",
        PluginKind::PathPlanner => "path_planner",
        PluginKind::RuntimeScheduler => "runtime_scheduler",
        PluginKind::VarDecorator => "var_decorator",
        PluginKind::Propagator => "propagator",
        PluginKind::SensorCluster => "sensor_cluster",
        PluginKind::CommCluster => "comm_cluster",
        PluginKind::CognitiveCluster => "cognitive_cluster",
        PluginKind::SensorFusion => "sensor_fusion",
        PluginKind::GenericService => "generic_service",
    }
}

pub(crate) fn unix_timestamp_seconds() -> i64 {
    SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap_or_default()
        .as_secs() as i64
}

pub(crate) fn unix_timestamp_millis() -> i64 {
    SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap_or_default()
        .as_millis() as i64
}

pub(crate) fn normalize_history_limit(limit: usize) -> usize {
    const DEFAULT_LIMIT: usize = 50;
    const MAX_LIMIT: usize = 500;

    match limit {
        0 => DEFAULT_LIMIT,
        value => value.min(MAX_LIMIT),
    }
}

pub(crate) fn normalize_positive_speed(raw: &str) -> Option<f64> {
    let value = raw.parse::<f64>().ok()?;
    if value.is_finite() && value > 0.0 {
        Some(value)
    } else {
        None
    }
}

pub(crate) fn format_speed(value: f64) -> String {
    let mut text = format!("{value:.3}");
    while text.contains('.') && text.ends_with('0') {
        text.pop();
    }
    if text.ends_with('.') {
        text.pop();
    }
    text
}

pub(crate) fn format_elapsed_millis(millis: u64) -> String {
    let days = millis / 86_400_000;
    let hours = (millis % 86_400_000) / 3_600_000;
    let minutes = (millis % 3_600_000) / 60_000;
    let seconds = (millis % 60_000) / 1_000;
    let remainder = millis % 1_000;

    format!("{days:02} {hours:02}:{minutes:02}:{seconds:02}.{remainder:03}")
}
