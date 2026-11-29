mod motion;

use gaeactor_model_sdk::{
    ModelPlugin, PluginBinding, PluginDescriptor, PluginError, PluginExecutionContext,
    PluginExecutionResult, PluginKind,
};
use serde_json::{Value, json};

use self::motion::{initialize_linear_trajectory_state, step_linear_trajectory};
use crate::common::serialize_kinematics;

#[derive(Debug)]
pub struct LinearTrajectoryPlugin;

impl ModelPlugin for LinearTrajectoryPlugin {
    fn descriptor(&self) -> PluginDescriptor {
        PluginDescriptor {
            id: "iagnt_dynamics_linear_trajectory".to_string(),
            name: "Linear Trajectory".to_string(),
            version: "0.1.0".to_string(),
            kind: PluginKind::Dynamics,
            supports: vec![
                "MissionDynamicsDefault".to_string(),
                "linear-trajectory".to_string(),
                "legacy-route-following".to_string(),
            ],
            capabilities: vec![
                "legacy-compatibility".to_string(),
                "time-based-route-following".to_string(),
                "waypoint-interpolation".to_string(),
            ],
        }
    }

    fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        Ok(serialize_kinematics(initialize_linear_trajectory_state(
            &binding.plugin_name,
            &binding.settings,
        )))
    }

    fn execute(
        &self,
        binding: &PluginBinding,
        context: &PluginExecutionContext,
        current_state: &Value,
        _command: Option<&gaeactor_model_sdk::PluginCommand>,
    ) -> Result<PluginExecutionResult, PluginError> {
        let state = step_linear_trajectory(
            &context.entity_id,
            &binding.settings,
            current_state,
            context.delta_seconds,
        );

        Ok(PluginExecutionResult {
            state: serialize_kinematics(state),
            emitted_events: vec![json!({
                "type": "linear_trajectory_step",
                "plugin": binding.plugin_name,
            })],
            diagnostics: vec!["linear trajectory step completed".to_string()],
        })
    }
}

#[cfg(test)]
mod tests {
    use gaeactor_model_sdk::{PluginExecutionContext, PluginModeDescriptor};
    use serde_json::json;

    use super::*;

    #[test]
    fn linear_trajectory_interpolates_waypoints_by_time() {
        let plugin = LinearTrajectoryPlugin;
        let binding = PluginBinding {
            plugin_name: "iagnt_dynamics_linear_trajectory".to_string(),
            plugin_kind: PluginKind::Dynamics,
            plugin_keyword: Some("MissionDynamicsDefault".to_string()),
            is_default: true,
            settings: json!({
                "waypoints": [{
                    "wps": [
                        { "wpsCore": [119.0, 24.0, 0.0, 1, 0] },
                        { "wpsCore": [120.0, 25.0, 10.0, 1, 10] },
                        { "wpsCore": [121.0, 26.0, 20.0, 1, 20] }
                    ]
                }]
            }),
            modes: vec![PluginModeDescriptor {
                mode_index: 0,
                mode_name: Some("RouteFollow".to_string()),
                mode_name_i18n: None,
                mode_keyword: Some("RouteFollow".to_string()),
                mode_param_type: None,
            }],
        };

        let initial = plugin
            .initialize_state(&binding)
            .expect("initialization should succeed");
        let step = plugin
            .execute(
                &binding,
                &PluginExecutionContext {
                    sim_id: Some("sim-1".to_string()),
                    entity_id: "runtime-agent-1".to_string(),
                    entity_kind: "MissionDynamicsDefault".to_string(),
                    delta_seconds: 5.0,
                    timestamp_ms: 1_000,
                },
                &initial,
                None,
            )
            .expect("execution should succeed");

        assert_eq!(step.state["position_meters"][0].as_f64(), Some(119.5));
        assert_eq!(step.state["position_meters"][1].as_f64(), Some(24.5));
        assert_eq!(step.state["position_meters"][2].as_f64(), Some(5.0));
        assert_eq!(
            step.state["metadata"]["linear_segment_index"].as_u64(),
            Some(0)
        );
    }
}
