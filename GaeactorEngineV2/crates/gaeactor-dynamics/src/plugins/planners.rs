use gaeactor_model_sdk::{
    ModelPlugin, PluginBinding, PluginCommand, PluginDescriptor, PluginError,
    PluginExecutionContext, PluginExecutionResult, PluginKind,
};
use serde_json::{Value, json};

#[derive(Debug)]
pub struct RouteFollowingPlannerPlugin;

impl ModelPlugin for RouteFollowingPlannerPlugin {
    fn descriptor(&self) -> PluginDescriptor {
        PluginDescriptor {
            id: "iagnt_pathplanner_route_following".to_string(),
            name: "Route Following Planner".to_string(),
            version: "0.1.0".to_string(),
            kind: PluginKind::PathPlanner,
            supports: vec!["generic".to_string()],
            capabilities: vec!["route-cache".to_string(), "active-waypoint".to_string()],
        }
    }

    fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        Ok(json!({
            "activeWaypointIndex": 0,
            "route": binding.settings.get("waypoints").cloned().unwrap_or_else(|| json!([])),
            "settings": binding.settings.clone(),
        }))
    }

    fn execute(
        &self,
        _binding: &PluginBinding,
        _context: &PluginExecutionContext,
        current_state: &Value,
        command: Option<&PluginCommand>,
    ) -> Result<PluginExecutionResult, PluginError> {
        let mut state = current_state.clone();
        if let Some(command) = command {
            if command.mode_keyword.as_deref() == Some("set_route") {
                state["route"] = command
                    .params
                    .get("waypoints")
                    .cloned()
                    .unwrap_or_else(|| json!([]));
                state["activeWaypointIndex"] = json!(0);
            }
        }

        Ok(PluginExecutionResult {
            state,
            emitted_events: vec![json!({"type": "path_planner_tick"})],
            diagnostics: vec!["route planner tick completed".to_string()],
        })
    }
}
