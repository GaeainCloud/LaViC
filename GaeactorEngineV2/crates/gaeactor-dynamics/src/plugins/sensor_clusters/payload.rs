use gaeactor_model_sdk::{
    ModelPlugin, PluginBinding, PluginCommand, PluginDescriptor, PluginError,
    PluginExecutionContext, PluginExecutionResult, PluginKind,
};
use serde_json::{Value, json};

#[derive(Debug)]
pub struct PayloadSensorClusterPlugin;

impl ModelPlugin for PayloadSensorClusterPlugin {
    fn descriptor(&self) -> PluginDescriptor {
        PluginDescriptor {
            id: "iagnt_sensorcluster_payload".to_string(),
            name: "Payload Sensor Cluster".to_string(),
            version: "0.1.0".to_string(),
            kind: PluginKind::SensorCluster,
            supports: vec!["generic".to_string(), "payload-sensors".to_string()],
            capabilities: vec![
                "sensor-configuration-state".to_string(),
                "tick-diagnostics".to_string(),
                "command-cache".to_string(),
            ],
        }
    }

    fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        Ok(json!({
            "settings": binding.settings.clone(),
            "sensors": binding.settings.get("sensors").cloned().unwrap_or_else(|| json!([])),
            "tickCount": 0,
            "lastTimestampMs": Value::Null,
            "lastCommand": Value::Null,
        }))
    }

    fn execute(
        &self,
        binding: &PluginBinding,
        context: &PluginExecutionContext,
        current_state: &Value,
        command: Option<&PluginCommand>,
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
                "plugin": binding.plugin_name,
                "keyword": binding.plugin_keyword,
                "sensorCount": sensor_count,
                "tickCount": tick_count,
            })],
            diagnostics: vec!["sensor cluster tick completed".to_string()],
        })
    }
}
