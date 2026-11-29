use crate::common::{
    EntityKinematics, apply_mode_command, apply_velocity_command, integrate_linear_motion,
    kinematics_from_settings, value_as_f64,
};
use gaeactor_model_sdk::PluginCommand;
use serde::{Deserialize, Serialize};
use serde_json::{Value, json};

const SHIP_SIMPLE_TUNING_KEY: &str = "ship_simple_tuning";
const PORT_REFERENCE_KEY: &str = "port_reference";

#[derive(Debug, Clone, Serialize, Deserialize)]
pub(crate) struct ShipSimpleTuning {
    pub min_speed_mps: f64,
    pub max_speed_mps: f64,
    pub acceleration_mps2: f64,
    pub max_yaw_rate_dps: f64,
    pub slow_distance_m: f64,
    pub idle_distance_m: f64,
    pub port_lon: Option<f64>,
    pub port_lat: Option<f64>,
    pub port_alt: f64,
    pub port_heading_deg: f64,
    pub port_speed_mps: f64,
}

impl Default for ShipSimpleTuning {
    fn default() -> Self {
        Self {
            min_speed_mps: 0.0,
            max_speed_mps: 15.0,
            acceleration_mps2: 2.0,
            max_yaw_rate_dps: 0.2,
            slow_distance_m: 1000.0,
            idle_distance_m: 35.0,
            port_lon: None,
            port_lat: None,
            port_alt: 0.0,
            port_heading_deg: 0.0,
            port_speed_mps: 0.0,
        }
    }
}

pub(crate) fn load_ship_simple_tuning(settings: &Value) -> ShipSimpleTuning {
    ShipSimpleTuning {
        min_speed_mps: settings.get("V_min").and_then(value_as_f64).unwrap_or(0.0),
        max_speed_mps: settings.get("V_max").and_then(value_as_f64).unwrap_or(15.0),
        acceleration_mps2: settings.get("a_max").and_then(value_as_f64).unwrap_or(2.0),
        max_yaw_rate_dps: settings
            .get("omega_max")
            .and_then(value_as_f64)
            .unwrap_or(0.2),
        slow_distance_m: settings
            .get("d_slow")
            .and_then(value_as_f64)
            .unwrap_or(1000.0),
        idle_distance_m: settings
            .get("dist_idle")
            .and_then(value_as_f64)
            .unwrap_or(35.0),
        port_lon: settings.get("port_lon").and_then(value_as_f64),
        port_lat: settings.get("port_lat").and_then(value_as_f64),
        port_alt: settings
            .get("port_alt")
            .and_then(value_as_f64)
            .unwrap_or(0.0),
        port_heading_deg: settings
            .get("port_azimuth")
            .and_then(value_as_f64)
            .unwrap_or(0.0),
        port_speed_mps: settings
            .get("port_speed")
            .and_then(value_as_f64)
            .unwrap_or(0.0),
    }
}

pub(crate) fn initialize_ship_simple_state(entity_id: &str, settings: &Value) -> EntityKinematics {
    let tuning = load_ship_simple_tuning(settings);
    let mut state = kinematics_from_settings(entity_id, settings);
    state.scalar_speed_mps = Some(tuning.port_speed_mps);
    state.attitude_deg[2] = tuning.port_heading_deg;
    state.position_meters[2] = tuning.port_alt;
    store_ship_simple_tuning(&mut state, &tuning);
    state
}

pub(crate) fn apply_ship_simple_command(
    state: &mut EntityKinematics,
    settings: &Value,
    command: Option<&PluginCommand>,
) {
    let Some(command) = command else {
        return;
    };
    let mut tuning = current_ship_simple_tuning(state, settings);
    apply_mode_command(state, command);
    apply_velocity_command(state, Some(command));

    if let Some(mode_index) = command.mode_index {
        match mode_index {
            0 | 1 | 3 | 20 | 21 | 22 => {
                if state.scalar_speed_mps.unwrap_or(0.0) <= 0.0 {
                    state.scalar_speed_mps = Some(tuning.port_speed_mps.max(tuning.min_speed_mps));
                }
            }
            2 => {
                state.scalar_speed_mps = Some(0.0);
                state.velocity_mps = [0.0, 0.0, 0.0];
            }
            31 => {
                if let Some(speed) = command.params.get("port_speed").and_then(value_as_f64) {
                    tuning.port_speed_mps = speed;
                    state.scalar_speed_mps = Some(speed);
                }
                if let Some(heading) = command.params.get("port_azimuth").and_then(value_as_f64) {
                    tuning.port_heading_deg = heading;
                    state.attitude_deg[2] = heading;
                }
                if let Some(port_lon) = command.params.get("port_lon").and_then(value_as_f64) {
                    tuning.port_lon = Some(port_lon);
                }
                if let Some(port_lat) = command.params.get("port_lat").and_then(value_as_f64) {
                    tuning.port_lat = Some(port_lat);
                }
                if let Some(port_alt) = command.params.get("port_alt").and_then(value_as_f64) {
                    tuning.port_alt = port_alt;
                    state.position_meters[2] = port_alt;
                }
            }
            _ => {}
        }
    }

    if let Some(heading) = command
        .params
        .get("heading")
        .and_then(value_as_f64)
        .or_else(|| command.params.get("azimuth").and_then(value_as_f64))
    {
        state.attitude_deg[2] = heading;
    }

    store_ship_simple_tuning(state, &tuning);
}

pub(crate) fn step_ship_simple(state: &mut EntityKinematics, settings: &Value, delta_seconds: f64) {
    let tuning = current_ship_simple_tuning(state, settings);
    let current_speed = state
        .scalar_speed_mps
        .unwrap_or(tuning.port_speed_mps)
        .clamp(
            tuning.min_speed_mps,
            tuning.max_speed_mps.max(tuning.min_speed_mps),
        );
    let yaw_rad = state.attitude_deg[2].to_radians();
    state.scalar_speed_mps = Some(current_speed);
    state.velocity_mps = [
        current_speed * yaw_rad.cos(),
        current_speed * yaw_rad.sin(),
        0.0,
    ];
    integrate_linear_motion(state, delta_seconds);
    store_ship_simple_tuning(state, &tuning);
}

fn current_ship_simple_tuning(state: &EntityKinematics, settings: &Value) -> ShipSimpleTuning {
    state
        .metadata
        .get(SHIP_SIMPLE_TUNING_KEY)
        .cloned()
        .and_then(|value| serde_json::from_value(value).ok())
        .unwrap_or_else(|| load_ship_simple_tuning(settings))
}

fn store_ship_simple_tuning(state: &mut EntityKinematics, tuning: &ShipSimpleTuning) {
    state.metadata.insert(
        SHIP_SIMPLE_TUNING_KEY.to_string(),
        serde_json::to_value(tuning).unwrap_or(Value::Null),
    );
    state.metadata.insert(
        PORT_REFERENCE_KEY.to_string(),
        json!({
            "lon": tuning.port_lon,
            "lat": tuning.port_lat,
            "alt": tuning.port_alt,
        }),
    );
}

#[cfg(test)]
mod tests {
    use serde_json::json;

    use super::*;

    #[test]
    fn ship_simple_port_override_persists_across_steps() {
        let settings = json!({
            "V_min": 0.0,
            "V_max": 12.0,
            "port_speed": 4.0,
            "port_azimuth": 90.0,
            "port_alt": 2.0
        });
        let mut state = initialize_ship_simple_state("ship-1", &settings);

        apply_ship_simple_command(
            &mut state,
            &settings,
            Some(&PluginCommand {
                mode_index: Some(31),
                mode_keyword: Some("AdjustPort".to_string()),
                params: json!({
                    "port_speed": 6.0,
                    "port_azimuth": 0.0,
                    "port_alt": 5.0
                }),
                force: true,
                ..PluginCommand::default()
            }),
        );
        step_ship_simple(&mut state, &settings, 2.0);

        assert_eq!(state.metadata["active_mode_index"], 31);
        assert_eq!(state.scalar_speed_mps, Some(6.0));
        assert_eq!(state.attitude_deg[2], 0.0);
        assert_eq!(state.position_meters[0], 12.0);
        assert_eq!(state.position_meters[2], 5.0);
        assert_eq!(state.metadata["port_reference"]["alt"], 5.0);
    }
}
