mod flocking;

use gaeactor_model_sdk::{
    ModelPlugin, PluginBinding, PluginCommand, PluginDescriptor, PluginError,
    PluginExecutionContext, PluginExecutionResult, PluginKind,
};
use serde_json::{Value, json};

use self::flocking::{
    FlockingTuning, NeighborSample, load_flocking_tuning, step_agent_with_neighbors,
};
use crate::common::{
    apply_mode_command, deserialize_or_default, kinematics_from_settings, serialize_kinematics,
};

#[derive(Debug)]
pub struct UuvFlockingPlugin;

impl ModelPlugin for UuvFlockingPlugin {
    fn descriptor(&self) -> PluginDescriptor {
        PluginDescriptor {
            id: "iagnt_dynamics_uuv_flocking".to_string(),
            name: "UUV Flocking".to_string(),
            version: "0.1.0".to_string(),
            kind: PluginKind::Dynamics,
            supports: vec!["UUVFlocking".to_string(), "uuv".to_string()],
            capabilities: vec![
                "flocking".to_string(),
                "underwater-motion".to_string(),
                "neighbor-steering".to_string(),
            ],
        }
    }

    fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        let tuning = load_flocking_tuning(&binding.settings);
        let mut state = kinematics_from_settings(&binding.plugin_name, &binding.settings);
        state.scalar_speed_mps = Some(tuning.max_speed_mps * 0.5);
        state.metadata.insert(
            "flocking_tuning".to_string(),
            serde_json::to_value(&tuning).unwrap_or(Value::Null),
        );
        Ok(serialize_kinematics(state))
    }

    fn execute(
        &self,
        _binding: &PluginBinding,
        context: &PluginExecutionContext,
        current_state: &Value,
        command: Option<&PluginCommand>,
    ) -> Result<PluginExecutionResult, PluginError> {
        let mut state = deserialize_or_default(current_state, &context.entity_id);
        state.entity_id = context.entity_id.clone();
        if let Some(command) = command {
            apply_mode_command(&mut state, command);
            if let Some(neighbors) = parse_neighbors(&command.params) {
                state.metadata.insert(
                    "neighbors".to_string(),
                    serde_json::to_value(neighbors).unwrap_or(Value::Null),
                );
            }
        }

        let tuning = state
            .metadata
            .get("flocking_tuning")
            .cloned()
            .and_then(|value| serde_json::from_value::<FlockingTuning>(value).ok())
            .unwrap_or_default();
        let neighbors = state
            .metadata
            .get("neighbors")
            .cloned()
            .and_then(|value| serde_json::from_value::<Vec<NeighborSample>>(value).ok())
            .unwrap_or_default();
        step_agent_with_neighbors(&mut state, &neighbors, &tuning, context.delta_seconds);

        Ok(PluginExecutionResult {
            state: serialize_kinematics(state),
            emitted_events: vec![json!({
                "type": "uuv_flocking_step",
                "plugin": _binding.plugin_name,
            })],
            diagnostics: vec!["uuv flocking step completed".to_string()],
        })
    }
}

fn parse_neighbors(params: &Value) -> Option<Vec<NeighborSample>> {
    serde_json::from_value(params.get("neighbors")?.clone()).ok()
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::common::EntityKinematics;
    use crate::plugins::dynamics::uuv_flocking::flocking::step_swarm;

    #[test]
    fn boids_swarm_converges_from_scattered_positions() {
        let tuning = FlockingTuning {
            separation_weight: 0.08,
            alignment_weight: 2.0,
            cohesion_weight: 5.0,
            neighbor_radius_m: 500.0,
            max_speed_mps: 10.0,
        };
        let mut states = vec![
            EntityKinematics {
                entity_id: "uuv-1".to_string(),
                position_meters: [0.0, 0.0, 0.0],
                velocity_mps: [2.0, 0.0, 0.0],
                scalar_speed_mps: Some(2.0),
                ..EntityKinematics::default()
            },
            EntityKinematics {
                entity_id: "uuv-2".to_string(),
                position_meters: [55.0, 0.0, 0.0],
                velocity_mps: [-2.0, 0.0, 0.0],
                scalar_speed_mps: Some(2.0),
                ..EntityKinematics::default()
            },
            EntityKinematics {
                entity_id: "uuv-3".to_string(),
                position_meters: [0.0, 55.0, 0.0],
                velocity_mps: [0.0, -2.0, 0.0],
                scalar_speed_mps: Some(2.0),
                ..EntityKinematics::default()
            },
            EntityKinematics {
                entity_id: "uuv-4".to_string(),
                position_meters: [-55.0, 0.0, 0.0],
                velocity_mps: [2.0, 0.0, 0.0],
                scalar_speed_mps: Some(2.0),
                ..EntityKinematics::default()
            },
            EntityKinematics {
                entity_id: "uuv-5".to_string(),
                position_meters: [0.0, -55.0, 0.0],
                velocity_mps: [0.0, 2.0, 0.0],
                scalar_speed_mps: Some(2.0),
                ..EntityKinematics::default()
            },
        ];

        for _ in 0..100 {
            step_swarm(&mut states, &tuning, 0.25);
        }

        for lhs in 0..states.len() {
            for rhs in (lhs + 1)..states.len() {
                let dx = states[lhs].position_meters[0] - states[rhs].position_meters[0];
                let dy = states[lhs].position_meters[1] - states[rhs].position_meters[1];
                let dz = states[lhs].position_meters[2] - states[rhs].position_meters[2];
                let distance = (dx * dx + dy * dy + dz * dz).sqrt();
                assert!(distance < 50.0, "pair distance too large: {distance}");
            }
        }
    }
}
