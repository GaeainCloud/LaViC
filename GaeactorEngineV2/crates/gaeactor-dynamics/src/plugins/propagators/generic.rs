use gaeactor_model_sdk::{
    ModelPlugin, PluginBinding, PluginCommand, PluginDescriptor, PluginError,
    PluginExecutionContext, PluginExecutionResult, PluginKind,
};
use serde_json::{Value, json};

#[derive(Debug)]
pub struct GenericPropagatorPlugin;

impl ModelPlugin for GenericPropagatorPlugin {
    fn descriptor(&self) -> PluginDescriptor {
        PluginDescriptor {
            id: "iagnt_propagator_generic".to_string(),
            name: "Generic Propagator".to_string(),
            version: "0.1.0".to_string(),
            kind: PluginKind::Propagator,
            supports: vec!["generic".to_string(), "payload-propagator".to_string()],
            capabilities: vec![
                "configuration-state".to_string(),
                "tick-diagnostics".to_string(),
                "command-cache".to_string(),
            ],
        }
    }

    fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        Ok(json!({
            "settings": binding.settings.clone(),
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
                "type": "propagator_tick",
                "plugin": binding.plugin_name,
                "keyword": binding.plugin_keyword,
                "tickCount": tick_count,
            })],
            diagnostics: vec!["propagator tick completed".to_string()],
        })
    }
}
