mod motion;

use gaeactor_model_sdk::{
    ModelPlugin, PluginBinding, PluginCommand, PluginDescriptor, PluginError,
    PluginExecutionContext, PluginExecutionResult, PluginKind,
};
use serde_json::{Value, json};

use self::motion::{
    apply_main_path_follower_command, initialize_main_path_follower_state, step_main_path_follower,
};
use crate::common::{deserialize_or_default, serialize_kinematics};

#[derive(Debug)]
pub struct GeneralMainPathFollowerPlugin;

impl ModelPlugin for GeneralMainPathFollowerPlugin {
    fn descriptor(&self) -> PluginDescriptor {
        PluginDescriptor {
            id: "iagnt_dynamics_general_mainpath_follower".to_string(),
            name: "General Main Path Follower".to_string(),
            version: "0.1.0".to_string(),
            kind: PluginKind::Dynamics,
            supports: vec![
                "GeneralMainPathFollower".to_string(),
                "formation-follower".to_string(),
            ],
            capabilities: vec!["leader-follow".to_string(), "offset-tracking".to_string()],
        }
    }

    fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        Ok(serialize_kinematics(initialize_main_path_follower_state(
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
        apply_main_path_follower_command(&mut state, &binding.settings, command);
        step_main_path_follower(&mut state, &binding.settings, context.delta_seconds);

        Ok(PluginExecutionResult {
            state: serialize_kinematics(state),
            emitted_events: vec![json!({
                "type": "formation_follow_step",
                "plugin": binding.plugin_name,
            })],
            diagnostics: vec!["general main path follower step completed".to_string()],
        })
    }
}
