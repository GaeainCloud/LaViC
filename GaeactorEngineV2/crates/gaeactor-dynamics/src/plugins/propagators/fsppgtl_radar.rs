use gaeactor_model_sdk::{
    ModelPlugin, PluginBinding, PluginCommand, PluginDescriptor, PluginError,
    PluginExecutionContext, PluginExecutionResult, PluginKind,
};
use serde_json::Value;

use super::common::{PropagatorFormula, execute_propagator, initialize_propagator_state};

#[derive(Debug)]
pub struct FreeSpaceRadarPropagatorPlugin;

impl ModelPlugin for FreeSpaceRadarPropagatorPlugin {
    fn descriptor(&self) -> PluginDescriptor {
        PluginDescriptor {
            id: "propagator_fsppgtl_radar".to_string(),
            name: "Free Space Propagation Loss Radar".to_string(),
            version: "0.1.0".to_string(),
            kind: PluginKind::Propagator,
            supports: vec!["radar".to_string(), "free-space".to_string()],
            capabilities: vec![
                "radar-path-loss-db".to_string(),
                "rcs".to_string(),
                "received-power".to_string(),
            ],
        }
    }

    fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        initialize_propagator_state(binding, "radar")
    }

    fn execute(
        &self,
        binding: &PluginBinding,
        context: &PluginExecutionContext,
        current_state: &Value,
        command: Option<&PluginCommand>,
    ) -> Result<PluginExecutionResult, PluginError> {
        execute_propagator(
            binding,
            context,
            current_state,
            command,
            PropagatorFormula::Radar,
        )
    }
}
