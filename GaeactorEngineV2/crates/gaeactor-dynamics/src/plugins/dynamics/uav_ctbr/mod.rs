mod motion;

use gaeactor_model_sdk::{
    ModelPlugin, PluginBinding, PluginCommand, PluginDescriptor, PluginError,
    PluginExecutionContext, PluginExecutionResult, PluginKind,
};
use serde_json::{Value, json};

use self::motion::{apply_uav_ctbr_command, initialize_uav_ctbr_state, step_uav_ctbr};
use crate::common::{deserialize_or_default, serialize_kinematics};

#[derive(Debug)]
pub struct UavCtbrPlugin;

impl ModelPlugin for UavCtbrPlugin {
    fn descriptor(&self) -> PluginDescriptor {
        PluginDescriptor {
            id: "iagnt_dynamics_uav_ctbr".to_string(),
            name: "UAV CTBR".to_string(),
            version: "0.1.0".to_string(),
            kind: PluginKind::Dynamics,
            supports: vec!["UAVCTBR".to_string(), "uav".to_string()],
            capabilities: vec![
                "mode-catalog".to_string(),
                "manual-ctbr".to_string(),
                "point-flight".to_string(),
            ],
        }
    }

    fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        Ok(serialize_kinematics(initialize_uav_ctbr_state(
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
        apply_uav_ctbr_command(&mut state, &binding.settings, command);
        step_uav_ctbr(&mut state, &binding.settings, context.delta_seconds);

        Ok(PluginExecutionResult {
            state: serialize_kinematics(state),
            emitted_events: vec![json!({
                "type": "uav_step",
                "plugin": binding.plugin_name,
            })],
            diagnostics: vec!["uav ctbr dynamics step completed".to_string()],
        })
    }
}
