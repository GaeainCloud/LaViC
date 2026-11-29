use gaeactor_model_sdk::{
    PluginBinding, PluginCommand, PluginError, PluginExecutionContext, PluginExecutionResult,
};
use serde_json::{Value, json};

pub fn initialize_sensor_cluster_state(
    binding: &PluginBinding,
    algorithm: &str,
) -> Result<Value, PluginError> {
    Ok(json!({
        "algorithm": algorithm,
        "settings": binding.settings.clone(),
        "sensors": binding.settings.get("sensors").cloned().unwrap_or_else(|| json!([])),
        "tickCount": 0,
        "lastTimestampMs": Value::Null,
        "lastCommand": Value::Null,
    }))
}

pub fn execute_sensor_cluster(
    binding: &PluginBinding,
    context: &PluginExecutionContext,
    current_state: &Value,
    command: Option<&PluginCommand>,
    algorithm: &str,
) -> Result<PluginExecutionResult, PluginError> {
    let mut state = current_state.clone();
    let tick_count = state
        .get("tickCount")
        .and_then(Value::as_u64)
        .unwrap_or_default()
        + 1;
    let sensor_count = state
        .get("sensors")
        .and_then(Value::as_array)
        .map(Vec::len)
        .unwrap_or_default();
    state["tickCount"] = json!(tick_count);
    state["entityId"] = json!(context.entity_id);
    state["entityKind"] = json!(context.entity_kind);
    state["lastTimestampMs"] = json!(context.timestamp_ms);
    state["deltaSeconds"] = json!(context.delta_seconds);
    if let Some(command) = command {
        state["lastCommand"] = serde_json::to_value(command).unwrap_or(Value::Null);
    }

    Ok(PluginExecutionResult {
        state,
        emitted_events: vec![json!({
            "type": "sensor_cluster_tick",
            "algorithm": algorithm,
            "plugin": binding.plugin_name,
            "keyword": binding.plugin_keyword,
            "sensorCount": sensor_count,
            "tickCount": tick_count,
        })],
        diagnostics: vec!["sensor cluster tick completed".to_string()],
    })
}
