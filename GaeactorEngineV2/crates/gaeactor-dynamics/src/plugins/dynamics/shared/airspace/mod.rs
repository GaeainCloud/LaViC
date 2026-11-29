use crate::common::{EntityKinematics, integrate_linear_motion};
use gaeactor_model_sdk::PluginCommand;

use super::{GenericDynamicsProfile, ProfileTuning};

pub(super) fn apply_mode(
    state: &mut EntityKinematics,
    profile: GenericDynamicsProfile,
    tuning: &ProfileTuning,
    command: &PluginCommand,
) {
    match (profile, command.mode_index) {
        (GenericDynamicsProfile::Vtol, Some(0)) => {
            state.scalar_speed_mps = Some(tuning.default_speed);
            state.velocity_mps[2] = tuning.climb_rate;
        }
        (GenericDynamicsProfile::Vtol, Some(1)) => {
            state.scalar_speed_mps = Some(tuning.default_speed.max(1.0));
            state.velocity_mps[2] = -tuning.climb_rate;
        }
        (GenericDynamicsProfile::Vtol, Some(2)) => {
            state.scalar_speed_mps = Some(0.0);
            state.velocity_mps = [0.0, 0.0, 0.0];
        }
        (GenericDynamicsProfile::Vtol, Some(3 | 20 | 21 | 22 | 31)) => {
            state.scalar_speed_mps = Some(tuning.default_speed);
            state.velocity_mps[2] = 0.0;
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
    let mut vertical_velocity = match profile {
        GenericDynamicsProfile::Vtol => state.velocity_mps[2],
        GenericDynamicsProfile::AirMover => state.velocity_mps[2],
        _ => 0.0,
    };
    if let Some((target_x, target_y, target_z)) = navigation_target(state) {
        let delta_x = target_x - state.position_meters[0];
        let delta_y = target_y - state.position_meters[1];
        if delta_x.abs() > f64::EPSILON || delta_y.abs() > f64::EPSILON {
            state.attitude_deg[2] = normalize_degrees(delta_y.atan2(delta_x).to_degrees());
        }
        if let Some(target_z) = target_z {
            vertical_velocity = (target_z - state.position_meters[2])
                .clamp(-tuning.climb_rate, tuning.climb_rate);
        }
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

fn navigation_target(state: &EntityKinematics) -> Option<(f64, f64, Option<f64>)> {
    let target = state.metadata.get("navigation_target")?;
    let lon = target.get("lon").and_then(|value| value.as_f64())?;
    let lat = target.get("lat").and_then(|value| value.as_f64())?;
    let hgt = target.get("hgt").and_then(|value| value.as_f64());
    Some((lon, lat, hgt))
}

fn normalize_degrees(value: f64) -> f64 {
    value.rem_euclid(360.0)
}
