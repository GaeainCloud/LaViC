use crate::common::{EntityKinematics, integrate_linear_motion};
use gaeactor_model_sdk::PluginCommand;
use serde_json::Value;

use super::{GenericDynamicsProfile, ProfileTuning};

pub(super) fn apply_mode(
    state: &mut EntityKinematics,
    profile: GenericDynamicsProfile,
    tuning: &ProfileTuning,
    command: &PluginCommand,
) {
    match (profile, command.mode_index) {
        (GenericDynamicsProfile::NavalSurface, Some(2)) => {
            state.scalar_speed_mps = Some(0.0);
            state.velocity_mps = [0.0, 0.0, 0.0];
        }
        (GenericDynamicsProfile::NavalSurface, Some(0 | 1 | 3 | 20 | 21 | 22 | 31)) => {
            state.scalar_speed_mps = Some(tuning.default_speed);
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
    let speed = state
        .scalar_speed_mps
        .unwrap_or(tuning.default_speed)
        .clamp(0.0, tuning.max_speed.max(0.0));
    let mut vertical_velocity = 0.0;

    if profile == GenericDynamicsProfile::UnderwaterFlocking {
        vertical_velocity = state
            .metadata
            .get("navigation_target")
            .and_then(|target| target.get("hgt"))
            .and_then(Value::as_f64)
            .map(|target_hgt| (target_hgt - state.position_meters[2]).clamp(-1.0, 1.0))
            .unwrap_or(0.0);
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
