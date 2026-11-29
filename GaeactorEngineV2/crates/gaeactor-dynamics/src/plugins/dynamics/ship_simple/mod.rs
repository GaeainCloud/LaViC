mod motion;

use gaeactor_model_sdk::{
    ModelPlugin, PluginBinding, PluginCommand, PluginDescriptor, PluginError,
    PluginExecutionContext, PluginExecutionResult, PluginKind,
};
use serde_json::{Value, json};

use self::motion::{apply_ship_simple_command, initialize_ship_simple_state, step_ship_simple};
use crate::common::{deserialize_or_default, serialize_kinematics};

#[derive(Debug)]
pub struct ShipSimplePlugin;

impl ModelPlugin for ShipSimplePlugin {
    fn descriptor(&self) -> PluginDescriptor {
        PluginDescriptor {
            id: "iagnt_dynamics_ship_simple".to_string(),
            name: "Ship Simple".to_string(),
            version: "0.1.0".to_string(),
            kind: PluginKind::Dynamics,
            supports: vec!["ShipSimple".to_string(), "ship".to_string()],
            capabilities: vec![
                "mode-catalog".to_string(),
                "port-return".to_string(),
                "heading-hold".to_string(),
            ],
        }
    }

    fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        Ok(serialize_kinematics(initialize_ship_simple_state(
            &binding.plugin_name,
            &binding.settings,
        )))
    }

    fn execute(
        &self,
        binding: &PluginBinding,
        context: &PluginExecutionContext,
        current_state: &Value,
        command: Option<&PluginCommand>,
    ) -> Result<PluginExecutionResult, PluginError> {
        let mut state = deserialize_or_default(current_state, &context.entity_id);
        state.entity_id = context.entity_id.clone();
        apply_ship_simple_command(&mut state, &binding.settings, command);
        step_ship_simple(&mut state, &binding.settings, context.delta_seconds);

        Ok(PluginExecutionResult {
            state: serialize_kinematics(state),
            emitted_events: vec![json!({
                "type": "ship_step",
                "plugin": binding.plugin_name,
            })],
            diagnostics: vec!["ship simple dynamics step completed".to_string()],
        })
    }
}
