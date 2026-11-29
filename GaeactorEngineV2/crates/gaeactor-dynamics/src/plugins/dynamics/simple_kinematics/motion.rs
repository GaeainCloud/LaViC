use crate::common::{
    EntityKinematics, apply_velocity_command, deserialize_or_default, integrate_linear_motion,
    kinematics_from_settings,
};
use gaeactor_model_sdk::PluginCommand;
use serde_json::Value;

pub(crate) fn initialize_simple_kinematics_state(
    entity_id: &str,
    settings: &Value,
) -> EntityKinematics {
    kinematics_from_settings(entity_id, settings)
}

pub(crate) fn step_simple_kinematics(
    entity_id: &str,
    current_state: &Value,
    command: Option<&PluginCommand>,
    delta_seconds: f64,
) -> EntityKinematics {
    let mut state = deserialize_or_default(current_state, entity_id);
    state.entity_id = entity_id.to_string();
    apply_velocity_command(&mut state, command);
    integrate_linear_motion(&mut state, delta_seconds);
    state
}
