use gaeactor_model_sdk::PluginError;
use serde_json::Value;
use sgp4::{Constants, Elements, MinutesSinceEpoch};

use crate::common::{EntityKinematics, kinematics_from_settings};

pub(crate) fn initialize_sgp4_state(
    entity_id: &str,
    settings: &Value,
) -> Result<EntityKinematics, PluginError> {
    let mut state = kinematics_from_settings(entity_id, settings);
    let (elements, constants) = load_elements_and_constants(settings)?;
    let prediction = constants
        .propagate(MinutesSinceEpoch(0.0))
        .map_err(|error| PluginError::ExecutionFailed {
            plugin: "iagnt_dynamics_sgp4".to_string(),
            reason: error.to_string(),
        })?;

    apply_prediction(&mut state, &prediction.position, &prediction.velocity);
    state.metadata.insert(
        "sgp4_object_name".to_string(),
        serde_json::json!(elements.object_name),
    );
    state.metadata.insert(
        "sgp4_norad_id".to_string(),
        serde_json::json!(elements.norad_id),
    );
    state.metadata.insert(
        "sgp4_minutes_since_epoch".to_string(),
        serde_json::json!(0.0),
    );
    state.metadata.insert(
        "sgp4_tle_line1".to_string(),
        serde_json::json!(tle_line1(settings)?),
    );
    state.metadata.insert(
        "sgp4_tle_line2".to_string(),
        serde_json::json!(tle_line2(settings)?),
    );
    Ok(state)
}

pub(crate) fn propagate_sgp4(
    state: &mut EntityKinematics,
    settings: &Value,
    delta_seconds: f64,
    requested_minutes_since_epoch: Option<f64>,
) -> Result<(), PluginError> {
    let (_, constants) = load_elements_and_constants(settings)?;
    let next_minutes = requested_minutes_since_epoch.unwrap_or_else(|| {
        state
            .metadata
            .get("sgp4_minutes_since_epoch")
            .and_then(Value::as_f64)
            .unwrap_or(0.0)
            + (delta_seconds / 60.0)
    });
    let prediction = constants
        .propagate(MinutesSinceEpoch(next_minutes))
        .map_err(|error| PluginError::ExecutionFailed {
            plugin: "iagnt_dynamics_sgp4".to_string(),
            reason: error.to_string(),
        })?;
    apply_prediction(state, &prediction.position, &prediction.velocity);
    state.metadata.insert(
        "sgp4_minutes_since_epoch".to_string(),
        serde_json::json!(next_minutes),
    );
    Ok(())
}

pub(crate) fn load_elements_and_constants(
    settings: &Value,
) -> Result<(Elements, Constants), PluginError> {
    let elements = Elements::from_tle(
        settings
            .get("tle_name")
            .and_then(Value::as_str)
            .map(ToString::to_string),
        tle_line1(settings)?.as_bytes(),
        tle_line2(settings)?.as_bytes(),
    )
    .map_err(|error| PluginError::InvalidBinding {
        plugin: "iagnt_dynamics_sgp4".to_string(),
        reason: error.to_string(),
    })?;
    let constants =
        Constants::from_elements(&elements).map_err(|error| PluginError::InvalidBinding {
            plugin: "iagnt_dynamics_sgp4".to_string(),
            reason: error.to_string(),
        })?;
    Ok((elements, constants))
}

fn tle_line1(settings: &Value) -> Result<String, PluginError> {
    settings
        .get("tle_line1")
        .or_else(|| settings.get("line1"))
        .and_then(Value::as_str)
        .map(ToString::to_string)
        .ok_or_else(|| PluginError::InvalidBinding {
            plugin: "iagnt_dynamics_sgp4".to_string(),
            reason: "missing tle_line1".to_string(),
        })
}

fn tle_line2(settings: &Value) -> Result<String, PluginError> {
    settings
        .get("tle_line2")
        .or_else(|| settings.get("line2"))
        .and_then(Value::as_str)
        .map(ToString::to_string)
        .ok_or_else(|| PluginError::InvalidBinding {
            plugin: "iagnt_dynamics_sgp4".to_string(),
            reason: "missing tle_line2".to_string(),
        })
}

fn apply_prediction(
    state: &mut EntityKinematics,
    position_km: &[f64; 3],
    velocity_km_s: &[f64; 3],
) {
    state.position_meters = [
        position_km[0] * 1000.0,
        position_km[1] * 1000.0,
        position_km[2] * 1000.0,
    ];
    state.velocity_mps = [
        velocity_km_s[0] * 1000.0,
        velocity_km_s[1] * 1000.0,
        velocity_km_s[2] * 1000.0,
    ];
    let speed = (state.velocity_mps[0].powi(2)
        + state.velocity_mps[1].powi(2)
        + state.velocity_mps[2].powi(2))
    .sqrt();
    state.scalar_speed_mps = Some(speed);
    if speed > 1e-6 {
        state.attitude_deg[2] = state.velocity_mps[1]
            .atan2(state.velocity_mps[0])
            .to_degrees();
        let horizontal_speed =
            (state.velocity_mps[0].powi(2) + state.velocity_mps[1].powi(2)).sqrt();
        state.attitude_deg[1] = state.velocity_mps[2]
            .atan2(horizontal_speed.max(1e-6))
            .to_degrees();
    }
}
