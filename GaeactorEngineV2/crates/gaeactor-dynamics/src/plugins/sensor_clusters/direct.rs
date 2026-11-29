use gaeactor_model_sdk::{
    ModelPlugin, PluginBinding, PluginCommand, PluginDescriptor, PluginError,
    PluginExecutionContext, PluginExecutionResult, PluginKind,
};
use serde_json::Value;

use super::common::{execute_sensor_cluster, initialize_sensor_cluster_state};

#[derive(Debug)]
pub struct DirectSensorClusterPlugin;

impl ModelPlugin for DirectSensorClusterPlugin {
    fn descriptor(&self) -> PluginDescriptor {
        PluginDescriptor {
            id: "sensorcluster_direct".to_string(),
            name: "Direct Sensor Cluster".to_string(),
            version: "0.1.0".to_string(),
            kind: PluginKind::SensorCluster,
            supports: vec!["direct".to_string(), "payload-sensors".to_string()],
            capabilities: vec![
                "direct-detection".to_string(),
                "suppression-gate".to_string(),
                "target-update".to_string(),
            ],
        }
    }

    fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        initialize_sensor_cluster_state(binding, "direct")
    }

    fn execute(
        &self,
        binding: &PluginBinding,
        context: &PluginExecutionContext,
        current_state: &Value,
        command: Option<&PluginCommand>,
    ) -> Result<PluginExecutionResult, PluginError> {
        execute_sensor_cluster(binding, context, current_state, command, "direct")
    }
}
