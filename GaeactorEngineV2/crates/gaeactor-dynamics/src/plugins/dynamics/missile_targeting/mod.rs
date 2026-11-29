mod guidance;

use gaeactor_model_sdk::{
    ModelPlugin, PluginBinding, PluginCommand, PluginDescriptor, PluginError,
    PluginExecutionContext, PluginExecutionResult, PluginKind,
};
use serde::{Deserialize, Serialize};
use serde_json::{Value, json};

use self::guidance::{ProportionalNavigation, add, dot, norm, normalize, scale, subtract};
use crate::common::{
    EntityKinematics, apply_mode_command, deserialize_or_default, kinematics_from_settings,
    serialize_kinematics, value_as_f64,
};

const MISSILE_TUNING_KEY: &str = "missile_targeting_tuning";
const TARGET_POSITION_KEY: &str = "target_position_meters";
const TARGET_VELOCITY_KEY: &str = "target_velocity_mps";

#[derive(Debug, Clone, Serialize, Deserialize)]
struct MissileTuning {
    nav_gain: f64,
    max_speed_mps: f64,
    launch_speed_mps: f64,
    boost_accel_mps2: f64,
    max_lateral_accel_mps2: f64,
    hit_radius_m: f64,
}

impl Default for MissileTuning {
    fn default() -> Self {
        Self {
            nav_gain: 4.0,
            max_speed_mps: 1200.0,
            launch_speed_mps: 300.0,
            boost_accel_mps2: 300.0,
            max_lateral_accel_mps2: 150.0,
            hit_radius_m: 10.0,
        }
    }
}

#[derive(Debug)]
pub struct MissileTargetingPlugin;

impl ModelPlugin for MissileTargetingPlugin {
    fn descriptor(&self) -> PluginDescriptor {
        PluginDescriptor {
            id: "iagnt_dynamics_missile_targeting".to_string(),
            name: "Missile Targeting".to_string(),
            version: "0.1.0".to_string(),
            kind: PluginKind::Dynamics,
            supports: vec!["MissileProNav".to_string(), "missile".to_string()],
            capabilities: vec![
                "launch".to_string(),
                "target-update".to_string(),
                "proportional-navigation".to_string(),
            ],
        }
    }

    fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        let tuning = load_missile_tuning(&binding.settings);
        let mut state = kinematics_from_settings(&binding.plugin_name, &binding.settings);
        state.scalar_speed_mps = Some(tuning.launch_speed_mps);
        if norm(state.velocity_mps) < 1e-6 {
            state.velocity_mps = [tuning.launch_speed_mps, 0.0, 0.0];
        }
        state
            .metadata
            .insert("pn_guidance_active".to_string(), json!(false));
        store_missile_tuning(&mut state, &tuning);
        Ok(serialize_kinematics(state))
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
        let tuning = current_missile_tuning(&state, &binding.settings);
        let mut emitted_events = vec![json!({
            "type": "missile_step",
            "plugin": binding.plugin_name,
        })];

        if let Some(command) = command {
            apply_mode_command(&mut state, command);
            apply_missile_command(&mut state, &tuning, command);
        }

        if let Some(target_position) = metadata_vec3(&state, TARGET_POSITION_KEY) {
            let target_velocity = metadata_vec3(&state, TARGET_VELOCITY_KEY).unwrap_or([0.0; 3]);
            let navigation = ProportionalNavigation::new(tuning.nav_gain);
            let range_vector = subtract(target_position, state.position_meters);
            let range = norm(range_vector);

            if range <= tuning.hit_radius_m {
                state.position_meters = target_position;
                state.velocity_mps = [0.0; 3];
                state.scalar_speed_mps = Some(0.0);
                state.metadata.insert("hit".to_string(), json!(true));
                emitted_events.push(json!({
                    "type": "target_hit",
                    "plugin": binding.plugin_name,
                    "entityId": context.entity_id,
                }));
            } else {
                let current_speed = norm(state.velocity_mps).max(tuning.launch_speed_mps);
                if current_speed < 1e-6 {
                    let initial_direction = normalize(range_vector);
                    state.velocity_mps = scale(initial_direction, tuning.launch_speed_mps);
                }

                let lateral_accel = clamp_vector_magnitude(
                    navigation.compute_lateral_accel(
                        target_position,
                        state.position_meters,
                        state.velocity_mps,
                        target_velocity,
                    ),
                    tuning.max_lateral_accel_mps2,
                );
                let accelerated_velocity = add(
                    state.velocity_mps,
                    scale(lateral_accel, context.delta_seconds),
                );
                let desired_speed = (current_speed
                    + tuning.boost_accel_mps2 * context.delta_seconds)
                    .clamp(tuning.launch_speed_mps, tuning.max_speed_mps);
                let direction = if norm(accelerated_velocity) < 1e-6 {
                    normalize(range_vector)
                } else {
                    normalize(accelerated_velocity)
                };
                state.velocity_mps = scale(direction, desired_speed);
                state.scalar_speed_mps = Some(desired_speed);
                let previous_offset = subtract(target_position, state.position_meters);
                for axis in 0..3 {
                    state.position_meters[axis] += state.velocity_mps[axis] * context.delta_seconds;
                }
                let next_offset = subtract(target_position, state.position_meters);
                if norm(next_offset) <= tuning.hit_radius_m
                    || dot(previous_offset, next_offset) <= 0.0
                {
                    state.position_meters = target_position;
                    state.velocity_mps = [0.0; 3];
                    state.scalar_speed_mps = Some(0.0);
                    state.metadata.insert("hit".to_string(), json!(true));
                    emitted_events.push(json!({
                        "type": "target_hit",
                        "plugin": binding.plugin_name,
                        "entityId": context.entity_id,
                    }));
                }
                update_attitude_from_velocity(&mut state);
            }
        } else {
            for axis in 0..3 {
                state.position_meters[axis] += state.velocity_mps[axis] * context.delta_seconds;
            }
            update_attitude_from_velocity(&mut state);
        }

        store_missile_tuning(&mut state, &tuning);
        Ok(PluginExecutionResult {
            state: serialize_kinematics(state),
            emitted_events,
            diagnostics: vec!["missile proportional-navigation step completed".to_string()],
        })
    }
}

fn apply_missile_command(
    state: &mut EntityKinematics,
    tuning: &MissileTuning,
    command: &PluginCommand,
) {
    if let Some(mode_index) = command.mode_index {
        match mode_index {
            0 => {
                state
                    .metadata
                    .insert("pn_guidance_active".to_string(), json!(true));
                let launch_speed = command
                    .params
                    .get("launch_speed")
                    .and_then(value_as_f64)
                    .unwrap_or(tuning.launch_speed_mps);
                state.scalar_speed_mps = Some(launch_speed);
                if let Some(target_position) = parse_target_position(&command.params) {
                    state
                        .metadata
                        .insert(TARGET_POSITION_KEY.to_string(), json!(target_position));
                    state.metadata.insert(
                        "navigation_target".to_string(),
                        json!({
                            "lon": target_position[0],
                            "lat": target_position[1],
                            "hgt": target_position[2],
                        }),
                    );
                    let direction = normalize(subtract(target_position, state.position_meters));
                    state.velocity_mps = scale(direction, launch_speed);
                }
            }
            30 => {
                if let Some(target_position) = parse_target_position(&command.params) {
                    state
                        .metadata
                        .insert(TARGET_POSITION_KEY.to_string(), json!(target_position));
                    state.metadata.insert(
                        "navigation_target".to_string(),
                        json!({
                            "lon": target_position[0],
                            "lat": target_position[1],
                            "hgt": target_position[2],
                        }),
                    );
                    state
                        .metadata
                        .insert("pn_guidance_active".to_string(), json!(true));
                }
                if let Some(target_velocity) = parse_target_velocity(&command.params) {
                    state
                        .metadata
                        .insert(TARGET_VELOCITY_KEY.to_string(), json!(target_velocity));
                }
            }
            _ => {}
        }
    }
}

fn load_missile_tuning(settings: &Value) -> MissileTuning {
    let configs = settings
        .get("missileConfigs")
        .cloned()
        .unwrap_or_else(|| settings.clone());
    MissileTuning {
        nav_gain: configs
            .get("nav_gain")
            .and_then(value_as_f64)
            .unwrap_or(4.0),
        max_speed_mps: configs
            .get("max_speed")
            .and_then(value_as_f64)
            .unwrap_or(1200.0),
        launch_speed_mps: configs
            .get("launch_speed")
            .and_then(value_as_f64)
            .unwrap_or(300.0),
        boost_accel_mps2: configs
            .get("boost_accel")
            .and_then(value_as_f64)
            .unwrap_or(300.0),
        max_lateral_accel_mps2: configs
            .get("max_lateral_accel")
            .and_then(value_as_f64)
            .unwrap_or(150.0),
        hit_radius_m: configs
            .get("hit_radius_m")
            .and_then(value_as_f64)
            .unwrap_or(10.0),
    }
}

fn current_missile_tuning(state: &EntityKinematics, settings: &Value) -> MissileTuning {
    state
        .metadata
        .get(MISSILE_TUNING_KEY)
        .cloned()
        .and_then(|value| serde_json::from_value(value).ok())
        .unwrap_or_else(|| load_missile_tuning(settings))
}

fn store_missile_tuning(state: &mut EntityKinematics, tuning: &MissileTuning) {
    state.metadata.insert(
        MISSILE_TUNING_KEY.to_string(),
        serde_json::to_value(tuning).unwrap_or(Value::Null),
    );
}

fn parse_target_position(params: &Value) -> Option<[f64; 3]> {
    if let Some(values) = params
        .get("target_position_meters")
        .and_then(Value::as_array)
    {
        if values.len() == 3 {
            return Some([
                values[0].as_f64().unwrap_or_default(),
                values[1].as_f64().unwrap_or_default(),
                values[2].as_f64().unwrap_or_default(),
            ]);
        }
    }

    let lon = params
        .get("target_longitude")
        .or_else(|| params.get("target_lon"))
        .or_else(|| params.get("point_lon"))
        .and_then(value_as_f64)?;
    let lat = params
        .get("target_latitude")
        .or_else(|| params.get("target_lat"))
        .or_else(|| params.get("point_lat"))
        .and_then(value_as_f64)?;
    let hgt = params
        .get("target_altitude")
        .or_else(|| params.get("target_hgt"))
        .or_else(|| params.get("point_hgt"))
        .and_then(value_as_f64)
        .unwrap_or(0.0);
    Some([lon, lat, hgt])
}

fn parse_target_velocity(params: &Value) -> Option<[f64; 3]> {
    let values = params
        .get("target_velocity_mps")
        .and_then(Value::as_array)?;
    if values.len() != 3 {
        return None;
    }
    Some([
        values[0].as_f64().unwrap_or_default(),
        values[1].as_f64().unwrap_or_default(),
        values[2].as_f64().unwrap_or_default(),
    ])
}

fn metadata_vec3(state: &EntityKinematics, key: &str) -> Option<[f64; 3]> {
    let value = state.metadata.get(key)?.as_array()?;
    if value.len() != 3 {
        return None;
    }
    Some([
        value[0].as_f64().unwrap_or_default(),
        value[1].as_f64().unwrap_or_default(),
        value[2].as_f64().unwrap_or_default(),
    ])
}

fn clamp_vector_magnitude(vector: [f64; 3], max_magnitude: f64) -> [f64; 3] {
    let magnitude = norm(vector);
    if magnitude <= max_magnitude || magnitude < 1e-6 {
        vector
    } else {
        scale(vector, max_magnitude / magnitude)
    }
}

fn update_attitude_from_velocity(state: &mut EntityKinematics) {
    let horizontal_speed = (state.velocity_mps[0].powi(2) + state.velocity_mps[1].powi(2)).sqrt();
    if horizontal_speed > 1e-6 {
        state.attitude_deg[2] = state.velocity_mps[1]
            .atan2(state.velocity_mps[0])
            .to_degrees();
    }
    let speed = norm(state.velocity_mps);
    if speed > 1e-6 {
        state.attitude_deg[1] = state.velocity_mps[2]
            .atan2(horizontal_speed.max(1e-6))
            .to_degrees();
    }
}

#[cfg(test)]
mod tests {
    use gaeactor_model_sdk::{PluginBinding, PluginExecutionContext, PluginModeDescriptor};

    use super::*;

    #[test]
    fn proportional_navigation_guides_missile_close_to_target() {
        let plugin = MissileTargetingPlugin;
        let binding = PluginBinding {
            plugin_name: "iagnt_dynamics_missile_targeting".to_string(),
            plugin_kind: PluginKind::Dynamics,
            plugin_keyword: Some("MissileProNav".to_string()),
            is_default: true,
            settings: json!({
                "missileConfigs": {
                    "launch_speed": 300.0,
                    "max_speed": 1500.0,
                    "boost_accel": 400.0,
                    "hit_radius_m": 10.0
                }
            }),
            modes: vec![PluginModeDescriptor {
                mode_index: 30,
                mode_name: Some("ChangeTargetLocation".to_string()),
                mode_name_i18n: None,
                mode_keyword: Some("ChangeTargetLocation".to_string()),
                mode_param_type: Some("Location".to_string()),
            }],
        };

        let mut state = plugin
            .initialize_state(&binding)
            .expect("missile state should initialize");
        let context = PluginExecutionContext {
            sim_id: Some("sim-guidance".to_string()),
            entity_id: "missile-1".to_string(),
            entity_kind: "MissileProNav".to_string(),
            delta_seconds: 0.1,
            timestamp_ms: 1000,
        };

        let result = plugin
            .execute(
                &binding,
                &context,
                &state,
                Some(&PluginCommand {
                    mode_index: Some(30),
                    mode_keyword: Some("ChangeTargetLocation".to_string()),
                    params: json!({
                        "target_position_meters": [1400.0, 0.0, 0.0],
                        "target_velocity_mps": [0.0, 0.0, 0.0]
                    }),
                    force: true,
                    ..PluginCommand::default()
                }),
            )
            .expect("target update should succeed");
        state = result.state;

        for tick in 0..50 {
            let result = plugin
                .execute(
                    &binding,
                    &PluginExecutionContext {
                        timestamp_ms: 1000 + ((tick + 1) as i64 * 100),
                        ..context.clone()
                    },
                    &state,
                    None,
                )
                .expect("guidance step should succeed");
            state = result.state;
        }

        let final_state: EntityKinematics =
            serde_json::from_value(state).expect("state should deserialize");
        let remaining = norm(subtract([1400.0, 0.0, 0.0], final_state.position_meters));
        assert!(remaining < 10.0, "remaining distance: {remaining}");
    }
}
