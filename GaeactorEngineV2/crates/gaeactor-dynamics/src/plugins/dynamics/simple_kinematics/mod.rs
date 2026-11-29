mod motion;

use gaeactor_model_sdk::{
    ModelPlugin, PluginBinding, PluginCommand, PluginDescriptor, PluginError,
    PluginExecutionContext, PluginExecutionResult, PluginKind,
};
use serde_json::{Value, json};

use self::motion::{initialize_simple_kinematics_state, step_simple_kinematics};
use crate::common::serialize_kinematics;

#[derive(Debug)]
pub struct SimpleKinematicsPlugin;

impl ModelPlugin for SimpleKinematicsPlugin {
    fn descriptor(&self) -> PluginDescriptor {
        PluginDescriptor {
            id: "iagnt_dynamics_simple_kinematics".to_string(),
            name: "Simple Kinematics".to_string(),
            version: "0.1.0".to_string(),
            kind: PluginKind::Dynamics,
            supports: vec!["generic".to_string()],
            capabilities: vec!["initialize-state".to_string(), "step-position".to_string()],
        }
    }

    fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        Ok(serialize_kinematics(initialize_simple_kinematics_state(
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
        let state = step_simple_kinematics(
            &context.entity_id,
            current_state,
            command,
            context.delta_seconds,
        );

        Ok(PluginExecutionResult {
            state: serialize_kinematics(state),
            emitted_events: vec![json!({
                "type": "dynamics_step",
                "plugin": binding.plugin_name,
            })],
            diagnostics: vec!["simple kinematics step completed".to_string()],
        })
    }
}
