use crate::common::{
    EntityKinematics, apply_mode_command, apply_velocity_command, integrate_linear_motion,
    kinematics_from_settings, value_as_f64,
};
use gaeactor_model_sdk::PluginCommand;
use serde::{Deserialize, Serialize};
use serde_json::Value;

const UAV_CTBR_TUNING_KEY: &str = "uav_ctbr_tuning";

#[derive(Debug, Clone, Serialize, Deserialize)]
pub(crate) struct UavCtbrTuning {
    pub cruise_speed_mps: f64,
    pub max_forward_speed_mps: f64,
    pub min_forward_speed_mps: f64,
    pub max_climb_rate_mps: f64,
    pub max_descend_rate_mps: f64,
    pub max_roll_rate_dps: f64,
    pub max_pitch_rate_dps: f64,
    pub max_yaw_rate_dps: f64,
    pub max_roll_deg: f64,
    pub max_pitch_deg: f64,
    pub hover_position_gain: f64,
    pub hover_velocity_gain: f64,
}

impl Default for UavCtbrTuning {
    fn default() -> Self {
        Self {
            cruise_speed_mps: 15.0,
            max_forward_speed_mps: 22.0,
            min_forward_speed_mps: 0.0,
            max_climb_rate_mps: 5.0,
            max_descend_rate_mps: 3.0,
            max_roll_rate_dps: 45.0,
            max_pitch_rate_dps: 45.0,
            max_yaw_rate_dps: 60.0,
            max_roll_deg: 25.0,
            max_pitch_deg: 20.0,
            hover_position_gain: 0.25,
            hover_velocity_gain: 0.8,
        }
    }
}

pub(crate) fn load_uav_ctbr_tuning(settings: &Value) -> UavCtbrTuning {
    UavCtbrTuning {
        cruise_speed_mps: settings
            .get("cruise_speed")
            .and_then(value_as_f64)
            .unwrap_or(15.0),
        max_forward_speed_mps: settings
            .get("max_forward_speed")
            .and_then(value_as_f64)
            .unwrap_or(22.0),
        min_forward_speed_mps: settings
            .get("min_forward_speed")
            .and_then(value_as_f64)
            .unwrap_or(0.0),
        max_climb_rate_mps: settings
            .get("max_climb_rate")
            .and_then(value_as_f64)
            .unwrap_or(5.0),
        max_descend_rate_mps: settings
            .get("max_descend_rate")
            .and_then(value_as_f64)
            .unwrap_or(3.0),
        max_roll_rate_dps: settings
            .get("max_roll_rate")
            .and_then(value_as_f64)
            .unwrap_or(45.0),
        max_pitch_rate_dps: settings
            .get("max_pitch_rate")
            .and_then(value_as_f64)
            .unwrap_or(45.0),
        max_yaw_rate_dps: settings
            .get("max_yaw_rate")
            .and_then(value_as_f64)
            .unwrap_or(60.0),
        max_roll_deg: settings
            .get("max_roll_deg")
            .and_then(value_as_f64)
            .unwrap_or(25.0),
        max_pitch_deg: settings
            .get("max_pitch_deg")
            .and_then(value_as_f64)
            .unwrap_or(20.0),
        hover_position_gain: settings
            .get("hover_position_gain")
            .and_then(value_as_f64)
            .unwrap_or(0.25),
        hover_velocity_gain: settings
            .get("hover_velocity_gain")
            .and_then(value_as_f64)
            .unwrap_or(0.8),
    }
}

pub(crate) fn initialize_uav_ctbr_state(entity_id: &str, settings: &Value) -> EntityKinematics {
    let tuning = load_uav_ctbr_tuning(settings);
    let mut state = kinematics_from_settings(entity_id, settings);
    state.scalar_speed_mps = Some(tuning.cruise_speed_mps);
    store_uav_ctbr_tuning(&mut state, &tuning);
    state
}

pub(crate) fn apply_uav_ctbr_command(
    state: &mut EntityKinematics,
    settings: &Value,
    command: Option<&PluginCommand>,
) {
    let Some(command) = command else {
        return;
    };
    let tuning = current_uav_ctbr_tuning(state, settings);
    apply_mode_command(state, command);
    apply_velocity_command(state, Some(command));

    if let Some(mode_index) = command.mode_index {
        match mode_index {
            0 => {
                if state.scalar_speed_mps.unwrap_or(0.0) <= 0.0 {
                    state.scalar_speed_mps = Some(tuning.cruise_speed_mps);
                }
                state.velocity_mps[2] = tuning.max_climb_rate_mps;
                state
                    .metadata
                    .insert("takeoff_target".to_string(), command.params.clone());
            }
            1 => {
                state.scalar_speed_mps = Some(tuning.min_forward_speed_mps);
                state.velocity_mps[2] = -tuning.max_descend_rate_mps;
                state
                    .metadata
                    .insert("landing_target".to_string(), command.params.clone());
            }
            2 => {
                state.scalar_speed_mps = Some(0.0);
                state.velocity_mps = [0.0, 0.0, 0.0];
            }
            3 => {
                if state.scalar_speed_mps.unwrap_or(0.0) <= 0.0 {
                    state.scalar_speed_mps = Some(tuning.cruise_speed_mps);
                }
                state.velocity_mps[2] = 0.0;
            }
            10 => {
                state
                    .metadata
                    .insert("manual_ctbr".to_string(), command.params.clone());
            }
            11 => {
                state
                    .metadata
                    .insert("manual_thrust".to_string(), command.params.clone());
            }
            12 => {
                state
                    .metadata
                    .insert("manual_roll".to_string(), command.params.clone());
            }
            13 => {
                state
                    .metadata
                    .insert("manual_pitch".to_string(), command.params.clone());
            }
            14 => {
                state
                    .metadata
                    .insert("manual_yaw".to_string(), command.params.clone());
            }
            20 => {
                state
                    .metadata
                    .insert("point_flight_target".to_string(), command.params.clone());
                if state.scalar_speed_mps.unwrap_or(0.0) <= 0.0 {
                    state.scalar_speed_mps = Some(tuning.cruise_speed_mps);
                }
            }
            21 => {
                state
                    .metadata
                    .insert("waypoint_route".to_string(), command.params.clone());
                if state.scalar_speed_mps.unwrap_or(0.0) <= 0.0 {
                    state.scalar_speed_mps = Some(tuning.cruise_speed_mps);
                }
            }
            _ => {}
        }
    }

    store_uav_ctbr_tuning(state, &tuning);
}

pub(crate) fn step_uav_ctbr(state: &mut EntityKinematics, settings: &Value, delta_seconds: f64) {
    let tuning = current_uav_ctbr_tuning(state, settings);
    let current_speed = state
        .scalar_speed_mps
        .unwrap_or(tuning.cruise_speed_mps)
        .clamp(
            tuning.min_forward_speed_mps,
            tuning
                .max_forward_speed_mps
                .max(tuning.min_forward_speed_mps),
        );
    let vertical_velocity =
        state.velocity_mps[2].clamp(-tuning.max_descend_rate_mps, tuning.max_climb_rate_mps);
    let yaw_rad = state.attitude_deg[2].to_radians();
    state.scalar_speed_mps = Some(current_speed);
    state.velocity_mps = [
        current_speed * yaw_rad.cos(),
        current_speed * yaw_rad.sin(),
        vertical_velocity,
    ];
    integrate_linear_motion(state, delta_seconds);
    store_uav_ctbr_tuning(state, &tuning);
}

fn current_uav_ctbr_tuning(state: &EntityKinematics, settings: &Value) -> UavCtbrTuning {
    state
        .metadata
        .get(UAV_CTBR_TUNING_KEY)
        .cloned()
        .and_then(|value| serde_json::from_value(value).ok())
        .unwrap_or_else(|| load_uav_ctbr_tuning(settings))
}

fn store_uav_ctbr_tuning(state: &mut EntityKinematics, tuning: &UavCtbrTuning) {
    state.metadata.insert(
        UAV_CTBR_TUNING_KEY.to_string(),
        serde_json::to_value(tuning).unwrap_or(Value::Null),
    );
}

#[cfg(test)]
mod tests {
    use serde_json::json;

    use super::*;

    #[test]
    fn uav_ctbr_point_flight_tracks_target_and_clamps_step() {
        let settings = json!({
            "cruise_speed": 15.0,
            "max_forward_speed": 22.0,
            "max_climb_rate": 5.0,
            "max_descend_rate": 3.0
        });
        let mut state = initialize_uav_ctbr_state("uav-1", &settings);

        apply_uav_ctbr_command(
            &mut state,
            &settings,
            Some(&PluginCommand {
                mode_index: Some(20),
                mode_keyword: Some("PointFlight".to_string()),
                params: json!({
                    "point_lon": 120.1,
                    "point_lat": 30.2,
                    "point_hgt": 80.0,
                    "speed": 30.0
                }),
                force: true,
                ..PluginCommand::default()
            }),
        );
        state.velocity_mps[2] = 8.0;
        step_uav_ctbr(&mut state, &settings, 1.0);

        assert_eq!(state.metadata["active_mode_index"], 20);
        assert_eq!(state.metadata["active_mode_keyword"], "PointFlight");
        assert_eq!(state.metadata["point_flight_target"]["point_lon"], 120.1);
        assert_eq!(state.scalar_speed_mps, Some(22.0));
        assert_eq!(state.velocity_mps[2], 5.0);
        assert_eq!(state.position_meters[0], 22.0);
        assert_eq!(state.position_meters[2], 5.0);
    }
}
