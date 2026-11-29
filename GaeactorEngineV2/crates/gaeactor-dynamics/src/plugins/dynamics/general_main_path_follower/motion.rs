use crate::common::{
    EntityKinematics, apply_mode_command, apply_velocity_command, first_number,
    integrate_linear_motion, kinematics_from_settings, parse_vector3,
};
use gaeactor_model_sdk::PluginCommand;
use serde::{Deserialize, Serialize};
use serde_json::{Value, json};

const MAIN_PATH_FOLLOWER_TUNING_KEY: &str = "main_path_follower_tuning";
const FOLLOW_REFERENCE_KEY: &str = "follow_reference";
const FOLLOW_OFFSET_KEY: &str = "follow_offset_meters";
const FOLLOW_TARGET_KEY: &str = "follow_target_position_meters";
const FOLLOW_DISTANCE_KEY: &str = "follow_distance_m";

#[derive(Debug, Clone, Serialize, Deserialize)]
pub(crate) struct MainPathFollowerTuning {
    pub follow_speed_mps: f64,
    pub max_follow_speed_mps: f64,
    pub catchup_gain: f64,
    pub arrival_distance_m: f64,
    pub max_vertical_speed_mps: f64,
    pub vertical_gain: f64,
    pub offset_meters: [f64; 3],
}

impl Default for MainPathFollowerTuning {
    fn default() -> Self {
        Self {
            follow_speed_mps: 12.0,
            max_follow_speed_mps: 30.0,
            catchup_gain: 0.25,
            arrival_distance_m: 5.0,
            max_vertical_speed_mps: 3.0,
            vertical_gain: 0.25,
            offset_meters: [0.0, 0.0, 0.0],
        }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
struct FollowReference {
    #[serde(default)]
    leader_id: Option<String>,
    position_meters: [f64; 3],
    #[serde(default)]
    velocity_mps: Option<[f64; 3]>,
}

pub(crate) fn load_main_path_follower_tuning(settings: &Value) -> MainPathFollowerTuning {
    let default_speed =
        first_number(settings, &["follow_speed", "cruise_speed", "speed"]).unwrap_or(12.0);
    let max_speed = first_number(settings, &["max_follow_speed", "max_speed", "V_max"])
        .unwrap_or(default_speed.max(30.0));

    MainPathFollowerTuning {
        follow_speed_mps: default_speed,
        max_follow_speed_mps: max_speed.max(default_speed),
        catchup_gain: first_number(settings, &["catchup_gain", "position_gain"]).unwrap_or(0.25),
        arrival_distance_m: first_number(settings, &["arrival_distance", "idle_distance"])
            .unwrap_or(5.0),
        max_vertical_speed_mps: first_number(
            settings,
            &["max_vertical_speed", "max_climb_rate", "max_vertical_rate"],
        )
        .unwrap_or(3.0),
        vertical_gain: first_number(settings, &["vertical_gain", "altitude_gain"]).unwrap_or(0.25),
        offset_meters: extract_offset_vector(settings).unwrap_or([0.0, 0.0, 0.0]),
    }
}

pub(crate) fn initialize_main_path_follower_state(
    entity_id: &str,
    settings: &Value,
) -> EntityKinematics {
    let tuning = load_main_path_follower_tuning(settings);
    let mut state = kinematics_from_settings(entity_id, settings);
    state.scalar_speed_mps = Some(tuning.follow_speed_mps);
    state
        .metadata
        .insert("follower_settings".to_string(), settings.clone());
    if let Some(reference) = extract_follow_reference(settings) {
        store_follow_reference(&mut state, &reference);
    }
    store_main_path_follower_tuning(&mut state, &tuning);
    store_follow_offset(&mut state, tuning.offset_meters);
    state
}

pub(crate) fn apply_main_path_follower_command(
    state: &mut EntityKinematics,
    settings: &Value,
    command: Option<&PluginCommand>,
) {
    let Some(command) = command else {
        return;
    };
    let tuning = current_main_path_follower_tuning(state, settings);

    apply_mode_command(state, command);
    apply_velocity_command(state, Some(command));
    state.metadata.insert(
        "last_follow_command".to_string(),
        serde_json::to_value(command).unwrap_or(Value::Null),
    );

    if let Some(reference) = extract_follow_reference(&command.params) {
        store_follow_reference(state, &reference);
    }
    if let Some(offset) = extract_offset_vector(&command.params) {
        store_follow_offset(state, offset);
    }

    match command.mode_index {
        Some(2) => {
            state.scalar_speed_mps = Some(0.0);
            state.velocity_mps = [0.0, 0.0, 0.0];
        }
        Some(_) if state.scalar_speed_mps.unwrap_or(0.0) <= 0.0 => {
            state.scalar_speed_mps = Some(tuning.follow_speed_mps);
        }
        _ => {}
    }

    store_main_path_follower_tuning(state, &tuning);
}

pub(crate) fn step_main_path_follower(
    state: &mut EntityKinematics,
    settings: &Value,
    delta_seconds: f64,
) {
    let tuning = current_main_path_follower_tuning(state, settings);
    state
        .metadata
        .insert("binding_settings".to_string(), settings.clone());

    let Some(reference) = current_follow_reference(state, settings) else {
        integrate_linear_motion(state, delta_seconds);
        store_main_path_follower_tuning(state, &tuning);
        return;
    };

    let offset = current_follow_offset(state, &tuning);
    let target_position = [
        reference.position_meters[0] + offset[0],
        reference.position_meters[1] + offset[1],
        reference.position_meters[2] + offset[2],
    ];
    let delta_x = target_position[0] - state.position_meters[0];
    let delta_y = target_position[1] - state.position_meters[1];
    let delta_z = target_position[2] - state.position_meters[2];
    let horizontal_distance = (delta_x.powi(2) + delta_y.powi(2)).sqrt();
    let total_distance = (horizontal_distance.powi(2) + delta_z.powi(2)).sqrt();

    state
        .metadata
        .insert(FOLLOW_TARGET_KEY.to_string(), json!(target_position));
    state
        .metadata
        .insert(FOLLOW_DISTANCE_KEY.to_string(), json!(total_distance));
    store_follow_reference(state, &reference);
    store_follow_offset(state, offset);

    if total_distance <= tuning.arrival_distance_m {
        apply_reference_station_keeping(state, &reference, &tuning);
    } else {
        apply_reference_catchup(
            state,
            &reference,
            &tuning,
            delta_x,
            delta_y,
            delta_z,
            total_distance,
        );
    }

    integrate_linear_motion(state, delta_seconds);
    store_main_path_follower_tuning(state, &tuning);
}

fn apply_reference_station_keeping(
    state: &mut EntityKinematics,
    reference: &FollowReference,
    tuning: &MainPathFollowerTuning,
) {
    if let Some(leader_velocity) = reference.velocity_mps {
        let horizontal_speed = (leader_velocity[0].powi(2) + leader_velocity[1].powi(2)).sqrt();
        state.scalar_speed_mps = Some(horizontal_speed.clamp(0.0, tuning.max_follow_speed_mps));
        if horizontal_speed > 1e-6 {
            state.attitude_deg[2] = leader_velocity[1].atan2(leader_velocity[0]).to_degrees();
        }
        state.velocity_mps = [
            leader_velocity[0],
            leader_velocity[1],
            leader_velocity[2].clamp(
                -tuning.max_vertical_speed_mps,
                tuning.max_vertical_speed_mps,
            ),
        ];
    } else {
        state.scalar_speed_mps = Some(0.0);
        state.velocity_mps = [0.0, 0.0, 0.0];
    }
}

fn apply_reference_catchup(
    state: &mut EntityKinematics,
    reference: &FollowReference,
    tuning: &MainPathFollowerTuning,
    delta_x: f64,
    delta_y: f64,
    delta_z: f64,
    total_distance: f64,
) {
    let requested_speed = state
        .scalar_speed_mps
        .unwrap_or(tuning.follow_speed_mps)
        .clamp(0.0, tuning.max_follow_speed_mps);
    let catchup_speed =
        (total_distance * tuning.catchup_gain).clamp(0.0, tuning.max_follow_speed_mps);
    let leader_horizontal_speed = reference
        .velocity_mps
        .map(|velocity| (velocity[0].powi(2) + velocity[1].powi(2)).sqrt())
        .unwrap_or(0.0);
    let horizontal_speed = catchup_speed
        .max(requested_speed)
        .max(leader_horizontal_speed)
        .clamp(0.0, tuning.max_follow_speed_mps);
    if delta_x.abs() > 1e-6 || delta_y.abs() > 1e-6 {
        state.attitude_deg[2] = delta_y.atan2(delta_x).to_degrees();
    }
    state.scalar_speed_mps = Some(horizontal_speed);
    state.velocity_mps = [
        horizontal_speed * state.attitude_deg[2].to_radians().cos(),
        horizontal_speed * state.attitude_deg[2].to_radians().sin(),
        (delta_z * tuning.vertical_gain).clamp(
            -tuning.max_vertical_speed_mps,
            tuning.max_vertical_speed_mps,
        ),
    ];
}

fn current_main_path_follower_tuning(
    state: &EntityKinematics,
    settings: &Value,
) -> MainPathFollowerTuning {
    state
        .metadata
        .get(MAIN_PATH_FOLLOWER_TUNING_KEY)
        .cloned()
        .and_then(|value| serde_json::from_value(value).ok())
        .unwrap_or_else(|| load_main_path_follower_tuning(settings))
}

fn store_main_path_follower_tuning(state: &mut EntityKinematics, tuning: &MainPathFollowerTuning) {
    state.metadata.insert(
        MAIN_PATH_FOLLOWER_TUNING_KEY.to_string(),
        serde_json::to_value(tuning).unwrap_or(Value::Null),
    );
}

fn current_follow_reference(state: &EntityKinematics, settings: &Value) -> Option<FollowReference> {
    state
        .metadata
        .get(FOLLOW_REFERENCE_KEY)
        .cloned()
        .and_then(|value| serde_json::from_value(value).ok())
        .or_else(|| extract_follow_reference(settings))
}

fn store_follow_reference(state: &mut EntityKinematics, reference: &FollowReference) {
    state.metadata.insert(
        FOLLOW_REFERENCE_KEY.to_string(),
        serde_json::to_value(reference).unwrap_or(Value::Null),
    );
}

fn current_follow_offset(state: &EntityKinematics, tuning: &MainPathFollowerTuning) -> [f64; 3] {
    state
        .metadata
        .get(FOLLOW_OFFSET_KEY)
        .and_then(|value| parse_vector3(Some(value)))
        .unwrap_or(tuning.offset_meters)
}

fn store_follow_offset(state: &mut EntityKinematics, offset: [f64; 3]) {
    state
        .metadata
        .insert(FOLLOW_OFFSET_KEY.to_string(), json!(offset));
}

fn extract_follow_reference(value: &Value) -> Option<FollowReference> {
    let source = value.get("leader_reference").unwrap_or(value);
    let position_meters = parse_vector3(source.get("leader_position_meters"))
        .or_else(|| parse_vector3(source.get("leader_position")))
        .or_else(|| parse_vector3(source.get("reference_position_meters")))
        .or_else(|| parse_vector3(source.get("target_position_meters")))
        .or_else(|| {
            component_vector(
                source,
                &["leader_x", "reference_x", "target_x"],
                &["leader_y", "reference_y", "target_y"],
                &[
                    "leader_z",
                    "reference_z",
                    "target_z",
                    "leader_alt",
                    "target_alt",
                ],
            )
        })?;
    let velocity_mps = parse_vector3(source.get("leader_velocity_mps"))
        .or_else(|| parse_vector3(source.get("leader_velocity")))
        .or_else(|| {
            component_vector(
                source,
                &["leader_vx", "reference_vx", "target_vx"],
                &["leader_vy", "reference_vy", "target_vy"],
                &["leader_vz", "reference_vz", "target_vz"],
            )
        });

    Some(FollowReference {
        leader_id: source
            .get("leader_id")
            .and_then(Value::as_str)
            .map(ToString::to_string),
        position_meters,
        velocity_mps,
    })
}

fn extract_offset_vector(value: &Value) -> Option<[f64; 3]> {
    parse_vector3(value.get("formation_offset_meters"))
        .or_else(|| parse_vector3(value.get("follow_offset_meters")))
        .or_else(|| parse_vector3(value.get("offset_meters")))
        .or_else(|| {
            component_vector(
                value,
                &["formation_offset_x", "follow_offset_x", "offset_x"],
                &["formation_offset_y", "follow_offset_y", "offset_y"],
                &["formation_offset_z", "follow_offset_z", "offset_z"],
            )
        })
}

fn component_vector(
    value: &Value,
    x_keys: &[&str],
    y_keys: &[&str],
    z_keys: &[&str],
) -> Option<[f64; 3]> {
    let x = first_number(value, x_keys)?;
    let y = first_number(value, y_keys)?;
    let z = first_number(value, z_keys).unwrap_or(0.0);
    Some([x, y, z])
}

#[cfg(test)]
mod tests {
    use serde_json::json;

    use super::*;

    #[test]
    fn main_path_follower_tracks_leader_reference_and_offset() {
        let settings = json!({
            "follow_speed": 12.0,
            "max_follow_speed": 24.0,
            "catchup_gain": 0.25,
            "arrival_distance": 2.0,
            "max_vertical_speed": 4.0,
            "vertical_gain": 0.5,
            "formation_offset_meters": [-20.0, 0.0, 0.0]
        });
        let mut state = initialize_main_path_follower_state("follower-1", &settings);

        apply_main_path_follower_command(
            &mut state,
            &settings,
            Some(&PluginCommand {
                mode_index: Some(20),
                mode_keyword: Some("LeaderFollow".to_string()),
                params: json!({
                    "leader_id": "lead-1",
                    "leader_position_meters": [100.0, 0.0, 8.0],
                    "leader_velocity_mps": [8.0, 0.0, 0.0],
                    "follow_offset_meters": [-10.0, 0.0, 0.0]
                }),
                force: true,
                ..PluginCommand::default()
            }),
        );
        step_main_path_follower(&mut state, &settings, 1.0);

        assert_eq!(state.metadata["active_mode_index"], 20);
        assert_eq!(state.metadata["follow_reference"]["leader_id"], "lead-1");
        assert_eq!(state.metadata["follow_target_position_meters"][0], 90.0);
        assert_eq!(
            state.metadata["follow_distance_m"],
            json!(90.35485598461214)
        );
        assert_eq!(state.position_meters[1], 0.0);
        assert_eq!(state.position_meters[2], 4.0);
        assert!(state.position_meters[0] > 22.0);
    }
}
