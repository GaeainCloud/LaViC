use std::collections::BTreeMap;

use gaeactor_model_sdk::PluginCommand;
use serde::{Deserialize, Serialize};
use serde_json::{Value, json};

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct EntityKinematics {
    pub entity_id: String,
    pub position_meters: [f64; 3],
    pub velocity_mps: [f64; 3],
    pub attitude_deg: [f64; 3],
    #[serde(default)]
    pub scalar_speed_mps: Option<f64>,
    #[serde(default)]
    pub metadata: BTreeMap<String, Value>,
}

pub(crate) fn kinematics_from_settings(entity_id: &str, settings: &Value) -> EntityKinematics {
    EntityKinematics {
        entity_id: entity_id.to_string(),
        position_meters: [0.0, 0.0, 0.0],
        velocity_mps: parse_vector3(settings.get("velocity_mps")).unwrap_or([0.0, 0.0, 0.0]),
        attitude_deg: parse_vector3(settings.get("attitude_deg")).unwrap_or([0.0, 0.0, 0.0]),
        scalar_speed_mps: settings.get("speed").and_then(Value::as_f64),
        metadata: BTreeMap::new(),
    }
}

pub(crate) fn deserialize_or_default(current_state: &Value, entity_id: &str) -> EntityKinematics {
    if current_state.is_null() {
        EntityKinematics {
            entity_id: entity_id.to_string(),
            ..EntityKinematics::default()
        }
    } else {
        serde_json::from_value(current_state.clone()).unwrap_or_else(|_| EntityKinematics {
            entity_id: entity_id.to_string(),
            ..EntityKinematics::default()
        })
    }
}

pub(crate) fn serialize_kinematics(state: EntityKinematics) -> Value {
    serde_json::to_value(state).expect("entity kinematics should serialize")
}

pub(crate) fn parse_vector3(value: Option<&Value>) -> Option<[f64; 3]> {
    let items = value?.as_array()?;
    if items.len() != 3 {
        return None;
    }

    Some([
        items[0].as_f64().unwrap_or_default(),
        items[1].as_f64().unwrap_or_default(),
        items[2].as_f64().unwrap_or_default(),
    ])
}

pub(crate) fn integrate_linear_motion(state: &mut EntityKinematics, delta_seconds: f64) {
    for idx in 0..3 {
        state.position_meters[idx] += state.velocity_mps[idx] * delta_seconds;
    }
}

pub(crate) fn apply_velocity_command(
    state: &mut EntityKinematics,
    command: Option<&PluginCommand>,
) {
    let Some(command) = command else {
        return;
    };

    if let Some(vector) = parse_vector3(command.params.get("velocity_mps")) {
        state.velocity_mps = vector;
    }
    if let Some(speed) = command.params.get("speed").and_then(Value::as_f64) {
        state.scalar_speed_mps = Some(speed);
    }
}

pub(crate) fn apply_mode_command(state: &mut EntityKinematics, command: &PluginCommand) {
    if let Some(mode_index) = command.mode_index {
        state
            .metadata
            .insert("active_mode_index".to_string(), json!(mode_index));
    }
    if let Some(mode_keyword) = &command.mode_keyword {
        state
            .metadata
            .insert("active_mode_keyword".to_string(), json!(mode_keyword));
    }
    if !command.params.is_null() {
        state
            .metadata
            .insert("last_mode_params".to_string(), command.params.clone());
    }
}

pub(crate) fn first_number(value: &Value, keys: &[&str]) -> Option<f64> {
    keys.iter()
        .find_map(|key| value.get(*key).and_then(value_as_f64))
}

pub(crate) fn value_as_f64(value: &Value) -> Option<f64> {
    match value {
        Value::Number(number) => number.as_f64(),
        Value::String(text) => text.parse::<f64>().ok(),
        _ => None,
    }
}
