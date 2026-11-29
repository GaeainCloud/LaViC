use gaeactor_model_sdk::{
    ModelPlugin, PluginBinding, PluginCommand, PluginDescriptor, PluginError,
    PluginExecutionContext, PluginExecutionResult, PluginKind,
};
use serde_json::{Value, json};

#[derive(Debug)]
pub struct ModeDispatchSchedulerPlugin;

impl ModelPlugin for ModeDispatchSchedulerPlugin {
    fn descriptor(&self) -> PluginDescriptor {
        PluginDescriptor {
            id: "iagnt_rscheduler_mode_dispatch".to_string(),
            name: "Mode Dispatch Scheduler".to_string(),
            version: "0.1.0".to_string(),
            kind: PluginKind::RuntimeScheduler,
            supports: vec!["generic".to_string()],
            capabilities: vec!["mode-dispatch".to_string(), "command-cache".to_string()],
        }
    }

    fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        Ok(json!({
            "activeModeIndex": binding.modes.first().map(|mode| mode.mode_index),
            "activeModeKeyword": binding
                .modes
                .first()
                .and_then(|mode| mode.mode_keyword.clone()),
            "settings": binding.settings.clone(),
        }))
    }

    fn execute(
        &self,
        _binding: &PluginBinding,
        _context: &PluginExecutionContext,
        current_state: &Value,
        command: Option<&PluginCommand>,
    ) -> Result<PluginExecutionResult, PluginError> {
        let mut state = current_state.clone();
        if let Some(command) = command {
            state["activeModeIndex"] = json!(command.mode_index);
            state["activeModeKeyword"] = json!(command.mode_keyword);
            state["lastCommand"] = serde_json::to_value(command).unwrap_or(Value::Null);
        }

        Ok(PluginExecutionResult {
            state,
            emitted_events: vec![json!({"type": "scheduler_tick"})],
            diagnostics: vec!["scheduler tick completed".to_string()],
        })
    }
}
