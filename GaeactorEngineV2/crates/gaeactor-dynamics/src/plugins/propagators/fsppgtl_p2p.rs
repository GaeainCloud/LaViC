use gaeactor_model_sdk::{
    ModelPlugin, PluginBinding, PluginCommand, PluginDescriptor, PluginError,
    PluginExecutionContext, PluginExecutionResult, PluginKind,
};
use serde_json::Value;

use super::common::{PropagatorFormula, execute_propagator, initialize_propagator_state};

#[derive(Debug)]
pub struct FreeSpaceP2pPropagatorPlugin;

impl ModelPlugin for FreeSpaceP2pPropagatorPlugin {
    fn descriptor(&self) -> PluginDescriptor {
        PluginDescriptor {
            id: "propagator_fsppgtl_p2p".to_string(),
            name: "Free Space Propagation Loss P2P".to_string(),
            version: "0.1.0".to_string(),
            kind: PluginKind::Propagator,
            supports: vec!["p2p".to_string(), "free-space".to_string()],
            capabilities: vec![
                "path-loss-db".to_string(),
                "received-power".to_string(),
                "configuration-state".to_string(),
            ],
        }
    }

    fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        initialize_propagator_state(binding, "p2p")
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
            PropagatorFormula::P2p,
        )
    }
}
