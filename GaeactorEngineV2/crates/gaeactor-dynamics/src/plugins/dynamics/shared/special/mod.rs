use crate::common::{EntityKinematics, integrate_linear_motion};
use gaeactor_model_sdk::PluginCommand;
use serde_json::json;

use super::{GenericDynamicsProfile, ProfileTuning};

pub(super) fn apply_mode(
    state: &mut EntityKinematics,
    profile: GenericDynamicsProfile,
    tuning: &ProfileTuning,
    command: &PluginCommand,
) {
    match (profile, command.mode_index) {
        (GenericDynamicsProfile::Missile, Some(0)) => {
            state.scalar_speed_mps = Some(tuning.max_speed);
            state
                .metadata
                .insert("launch_state".to_string(), json!("launched"));
        }
        (GenericDynamicsProfile::Missile, Some(1)) => {
            state.scalar_speed_mps = Some(0.0);
            state.velocity_mps = [0.0, 0.0, 0.0];
            state
                .metadata
                .insert("launch_state".to_string(), json!("self_destroyed"));
        }
        (GenericDynamicsProfile::Missile, Some(30)) => {
            state
                .metadata
                .insert("target_update".to_string(), command.params.clone());
        }
        (GenericDynamicsProfile::ExternalBridge, _) => {
            state
                .metadata
                .insert("external_command".to_string(), command.params.clone());
        }
        (GenericDynamicsProfile::Orbital, _) => {
            state
                .metadata
                .insert("propagation_command".to_string(), command.params.clone());
        }
        (_, Some(_)) => {
            if state.scalar_speed_mps.is_none() {
                state.scalar_speed_mps = Some(tuning.default_speed);
            }
        }
        (_, None) => {}
    }
}

pub(super) fn step(
    state: &mut EntityKinematics,
    profile: GenericDynamicsProfile,
    tuning: &ProfileTuning,
    delta_seconds: f64,
) {
    let mut speed = state
        .scalar_speed_mps
        .unwrap_or(tuning.default_speed)
        .clamp(0.0, tuning.max_speed.max(0.0));
    let mut vertical_velocity = state.velocity_mps[2];

    match profile {
        GenericDynamicsProfile::ExternalBridge => {
            speed = 0.0;
            vertical_velocity = 0.0;
        }
        GenericDynamicsProfile::Orbital => {
            state.attitude_deg[2] += 4.0 * delta_seconds;
        }
        GenericDynamicsProfile::Missile => {
            if speed == 0.0 {
                speed = tuning.default_speed;
            }
        }
        _ => {}
    }

    let yaw_rad = state.attitude_deg[2].to_radians();
    state.scalar_speed_mps = Some(speed);
    state.velocity_mps = [
        speed * yaw_rad.cos(),
        speed * yaw_rad.sin(),
        vertical_velocity,
    ];
    integrate_linear_motion(state, delta_seconds);
}
