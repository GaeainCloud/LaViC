mod landing;
mod takeoff;

use gaeactor_model_sdk::{
    ModelPlugin, PluginBinding, PluginCommand, PluginDescriptor, PluginError,
    PluginExecutionContext, PluginExecutionResult, PluginKind,
};
use serde_json::{Value, json};

use self::{landing::step_landing, takeoff::step_takeoff};
use crate::common::{
    EntityKinematics, apply_mode_command, deserialize_or_default, kinematics_from_settings,
    serialize_kinematics, value_as_f64,
};

#[derive(Debug)]
pub struct CarrierBasedAircraftPlugin;

impl ModelPlugin for CarrierBasedAircraftPlugin {
    fn descriptor(&self) -> PluginDescriptor {
        PluginDescriptor {
            id: "iagnt_dynamics_carrier_based_aircraft".to_string(),
            name: "Carrier Based Aircraft".to_string(),
            version: "0.1.0".to_string(),
            kind: PluginKind::Dynamics,
            supports: vec!["CarrierBasedAircraft".to_string(), "fixed-wing".to_string()],
            capabilities: vec![
                "carrier-takeoff".to_string(),
                "carrier-landing".to_string(),
                "deck-operations".to_string(),
            ],
        }
    }

    fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        let mut state = kinematics_from_settings(&binding.plugin_name, &binding.settings);
        state.scalar_speed_mps = Some(
            binding
                .settings
                .get("initial_speed")
                .and_then(value_as_f64)
                .unwrap_or(0.0),
        );
        state
            .metadata
            .insert("carrier_phase".to_string(), json!("idle"));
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

        if let Some(command) = command {
            apply_mode_command(&mut state, command);
            apply_carrier_command(&mut state, command);
        }

        let catapult_accel = binding
            .settings
            .get("catapult_accel_mps2")
            .and_then(value_as_f64)
            .unwrap_or(30.0);
        let launch_duration = binding
            .settings
            .get("launch_duration_s")
            .and_then(value_as_f64)
            .unwrap_or(3.0);
        let launch_vertical_speed = binding
            .settings
            .get("launch_vertical_speed_mps")
            .and_then(value_as_f64)
            .unwrap_or(12.0);
        let arrest_accel = binding
            .settings
            .get("arrest_accel_mps2")
            .and_then(value_as_f64)
            .unwrap_or(-20.0);

        match state
            .metadata
            .get("carrier_phase")
            .and_then(Value::as_str)
            .unwrap_or("idle")
        {
            "takeoff" => step_takeoff(
                &mut state,
                context.delta_seconds,
                catapult_accel,
                launch_duration,
                launch_vertical_speed,
            ),
            "landing" => step_landing(&mut state, context.delta_seconds, arrest_accel),
            _ => {
                let speed = state.scalar_speed_mps.unwrap_or(0.0);
                state.velocity_mps = [speed, 0.0, state.velocity_mps[2]];
                for axis in 0..3 {
                    state.position_meters[axis] += state.velocity_mps[axis] * context.delta_seconds;
                }
            }
        }

        Ok(PluginExecutionResult {
            state: serialize_kinematics(state),
            emitted_events: vec![json!({
                "type": "carrier_based_aircraft_step",
                "plugin": binding.plugin_name,
            })],
            diagnostics: vec!["carrier based aircraft step completed".to_string()],
        })
    }
}

fn apply_carrier_command(state: &mut EntityKinematics, command: &PluginCommand) {
    match command.mode_index {
        Some(0) => {
            state
                .metadata
                .insert("carrier_phase".to_string(), json!("takeoff"));
            state
                .metadata
                .insert("carrier_phase_elapsed_s".to_string(), json!(0.0));
        }
        Some(1) => {
            state
                .metadata
                .insert("carrier_phase".to_string(), json!("landing"));
            state
                .metadata
                .insert("carrier_phase_elapsed_s".to_string(), json!(0.0));
        }
        _ => {}
    }
}

#[cfg(test)]
mod tests {
    use gaeactor_model_sdk::{PluginBinding, PluginExecutionContext};

    use super::*;

    #[test]
    fn carrier_takeoff_reaches_launch_speed_after_three_seconds() {
        let plugin = CarrierBasedAircraftPlugin;
        let binding = PluginBinding {
            plugin_name: "iagnt_dynamics_carrier_based_aircraft".to_string(),
            plugin_kind: PluginKind::Dynamics,
            plugin_keyword: Some("CarrierBasedAircraft".to_string()),
            is_default: true,
            settings: json!({}),
            modes: Vec::new(),
        };
        let mut state = plugin
            .initialize_state(&binding)
            .expect("carrier state should initialize");
        let context = PluginExecutionContext {
            sim_id: Some("sim-carrier".to_string()),
            entity_id: "carrier-aircraft-1".to_string(),
            entity_kind: "CarrierBasedAircraft".to_string(),
            delta_seconds: 1.0,
            timestamp_ms: 1000,
        };

        state = plugin
            .execute(
                &binding,
                &context,
                &state,
                Some(&PluginCommand {
                    mode_index: Some(0),
                    ..PluginCommand::default()
                }),
            )
            .expect("takeoff command should succeed")
            .state;
        for tick in 0..3 {
            state = plugin
                .execute(
                    &binding,
                    &PluginExecutionContext {
                        timestamp_ms: 1000 + ((tick + 1) as i64 * 1000),
                        ..context.clone()
                    },
                    &state,
                    None,
                )
                .expect("takeoff step should succeed")
                .state;
        }
        let state: EntityKinematics =
            serde_json::from_value(state).expect("state should deserialize");
        assert!(state.scalar_speed_mps.unwrap_or_default() >= 90.0);
    }

    #[test]
    fn carrier_landing_stops_after_five_seconds() {
        let plugin = CarrierBasedAircraftPlugin;
        let binding = PluginBinding {
            plugin_name: "iagnt_dynamics_carrier_based_aircraft".to_string(),
            plugin_kind: PluginKind::Dynamics,
            plugin_keyword: Some("CarrierBasedAircraft".to_string()),
            is_default: true,
            settings: json!({
                "initial_speed": 100.0
            }),
            modes: Vec::new(),
        };
        let mut state = plugin
            .initialize_state(&binding)
            .expect("carrier state should initialize");
        let context = PluginExecutionContext {
            sim_id: Some("sim-carrier".to_string()),
            entity_id: "carrier-aircraft-2".to_string(),
            entity_kind: "CarrierBasedAircraft".to_string(),
            delta_seconds: 1.0,
            timestamp_ms: 1000,
        };

        state = plugin
            .execute(
                &binding,
                &context,
                &state,
                Some(&PluginCommand {
                    mode_index: Some(1),
                    ..PluginCommand::default()
                }),
            )
            .expect("landing command should succeed")
            .state;
        for tick in 0..5 {
            state = plugin
                .execute(
                    &binding,
                    &PluginExecutionContext {
                        timestamp_ms: 1000 + ((tick + 1) as i64 * 1000),
                        ..context.clone()
                    },
                    &state,
                    None,
                )
                .expect("landing step should succeed")
                .state;
        }
        let state: EntityKinematics =
            serde_json::from_value(state).expect("state should deserialize");
        assert!(state.scalar_speed_mps.unwrap_or_default() <= f64::EPSILON);
    }
}
