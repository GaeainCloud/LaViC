use gaeactor_model_sdk::{
    ModelPlugin, PluginBinding, PluginCommand, PluginDescriptor, PluginError,
    PluginExecutionContext, PluginExecutionResult, PluginKind,
};
use serde_json::{Value, json};

#[derive(Debug)]
pub struct PassthroughVarDecoratorPlugin;

impl ModelPlugin for PassthroughVarDecoratorPlugin {
    fn descriptor(&self) -> PluginDescriptor {
        PluginDescriptor {
            id: "iagnt_vardecorator_passthrough".to_string(),
            name: "Passthrough Var Decorator".to_string(),
            version: "0.1.0".to_string(),
            kind: PluginKind::VarDecorator,
            supports: vec!["generic".to_string()],
            capabilities: vec!["value-decoration".to_string()],
        }
    }

    fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        Ok(json!({
            "settings": binding.settings.clone(),
            "lastValue": Value::Null,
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
            state["lastValue"] = command.params.clone();
        }

        Ok(PluginExecutionResult {
            state,
            emitted_events: vec![json!({"type": "var_decorator_tick"})],
            diagnostics: vec!["var decorator tick completed".to_string()],
        })
    }
}
