mod propagation;

use gaeactor_model_sdk::{
    ModelPlugin, PluginBinding, PluginCommand, PluginDescriptor, PluginError,
    PluginExecutionContext, PluginExecutionResult, PluginKind,
};
use serde_json::{Value, json};

use self::propagation::{initialize_sgp4_state, propagate_sgp4};
use crate::common::{deserialize_or_default, serialize_kinematics};

#[derive(Debug)]
pub struct Sgp4Plugin;

impl ModelPlugin for Sgp4Plugin {
    fn descriptor(&self) -> PluginDescriptor {
        PluginDescriptor {
            id: "iagnt_dynamics_sgp4".to_string(),
            name: "SGP4".to_string(),
            version: "0.1.0".to_string(),
            kind: PluginKind::Dynamics,
            supports: vec!["SGP4".to_string(), "satellite".to_string()],
            capabilities: vec![
                "orbital-propagation".to_string(),
                "tle-ingestion".to_string(),
                "ephemeris-step".to_string(),
            ],
        }
    }

    fn validate_binding(&self, binding: &PluginBinding) -> Result<(), PluginError> {
        if binding.settings.get("tle_line1").is_none() && binding.settings.get("line1").is_none() {
            return Err(PluginError::InvalidBinding {
                plugin: "iagnt_dynamics_sgp4".to_string(),
                reason: "missing tle_line1".to_string(),
            });
        }
        if binding.settings.get("tle_line2").is_none() && binding.settings.get("line2").is_none() {
            return Err(PluginError::InvalidBinding {
                plugin: "iagnt_dynamics_sgp4".to_string(),
                reason: "missing tle_line2".to_string(),
            });
        }
        Ok(())
    }

    fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        Ok(serialize_kinematics(initialize_sgp4_state(
            &binding.plugin_name,
            &binding.settings,
        )?))
    }

    fn execute(
        &self,
        binding: &PluginBinding,
        _context: &PluginExecutionContext,
        current_state: &Value,
        command: Option<&PluginCommand>,
    ) -> Result<PluginExecutionResult, PluginError> {
        let mut state = deserialize_or_default(current_state, &binding.plugin_name);
        let explicit_minutes = command
            .and_then(|command| command.params.get("minutes_since_epoch"))
            .and_then(Value::as_f64);
        propagate_sgp4(
            &mut state,
            &binding.settings,
            _context.delta_seconds,
            explicit_minutes,
        )?;

        Ok(PluginExecutionResult {
            state: serialize_kinematics(state),
            emitted_events: vec![json!({
                "type": "sgp4_step",
                "plugin": binding.plugin_name,
            })],
            diagnostics: vec!["sgp4 orbital propagation step completed".to_string()],
        })
    }
}

#[cfg(test)]
mod tests {
    use gaeactor_model_sdk::{PluginBinding, PluginExecutionContext};
    use sgp4::{Constants, Elements, MinutesSinceEpoch};

    use super::*;
    use crate::common::EntityKinematics;

    #[test]
    fn sgp4_plugin_matches_reference_propagation_after_one_day() {
        let binding = PluginBinding {
            plugin_name: "iagnt_dynamics_sgp4".to_string(),
            plugin_kind: PluginKind::Dynamics,
            plugin_keyword: Some("SGP4".to_string()),
            is_default: true,
            settings: json!({
                "tle_name": "ISS (ZARYA)",
                "tle_line1": "1 25544U 98067A   24120.51782528  .00016717  00000+0  30092-3 0  9995",
                "tle_line2": "2 25544  51.6393 160.4574 0003580 140.6673 205.7250 15.50957692452123"
            }),
            modes: Vec::new(),
        };
        let plugin = Sgp4Plugin;
        let state = plugin
            .initialize_state(&binding)
            .expect("sgp4 state should initialize");

        let result = plugin
            .execute(
                &binding,
                &PluginExecutionContext {
                    sim_id: Some("sim-sgp4".to_string()),
                    entity_id: "iss-1".to_string(),
                    entity_kind: "satellite".to_string(),
                    delta_seconds: 24.0 * 60.0 * 60.0,
                    timestamp_ms: 1000,
                },
                &state,
                None,
            )
            .expect("sgp4 step should succeed");
        let propagated: EntityKinematics =
            serde_json::from_value(result.state).expect("state should deserialize");

        let elements = Elements::from_tle(
            Some("ISS (ZARYA)".to_string()),
            b"1 25544U 98067A   24120.51782528  .00016717  00000+0  30092-3 0  9995",
            b"2 25544  51.6393 160.4574 0003580 140.6673 205.7250 15.50957692452123",
        )
        .expect("tle should parse");
        let constants = Constants::from_elements(&elements).expect("sgp4 constants should build");
        let prediction = constants
            .propagate(MinutesSinceEpoch(24.0 * 60.0))
            .expect("reference propagation should succeed");
        let reference_position = [
            prediction.position[0] * 1000.0,
            prediction.position[1] * 1000.0,
            prediction.position[2] * 1000.0,
        ];
        let distance = ((propagated.position_meters[0] - reference_position[0]).powi(2)
            + (propagated.position_meters[1] - reference_position[1]).powi(2)
            + (propagated.position_meters[2] - reference_position[2]).powi(2))
        .sqrt();

        assert!(
            distance < 10_000.0,
            "sgp4 distance error too large: {distance}"
        );
    }
}
