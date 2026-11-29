use gaeactor_model_sdk::{
    ModelPlugin, PluginBinding, PluginCommand, PluginDescriptor, PluginError,
    PluginExecutionContext, PluginExecutionResult, PluginKind,
};
use serde_json::Value;

use super::common::{execute_sensor_cluster, initialize_sensor_cluster_state};

#[derive(Debug)]
pub struct SimpleDetectionSensorClusterPlugin;

impl ModelPlugin for SimpleDetectionSensorClusterPlugin {
    fn descriptor(&self) -> PluginDescriptor {
        PluginDescriptor {
            id: "sensorcluster_simple_detection_v1".to_string(),
            name: "Simple Detection Sensor Cluster".to_string(),
            version: "0.1.0".to_string(),
            kind: PluginKind::SensorCluster,
            supports: vec![
                "simple-detection".to_string(),
                "payload-sensors".to_string(),
            ],
            capabilities: vec![
                "detection-echo".to_string(),
                "target-list".to_string(),
                "tick-diagnostics".to_string(),
            ],
        }
    }

    fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        initialize_sensor_cluster_state(binding, "simple-detection")
    }

    fn execute(
        &self,
        binding: &PluginBinding,
        context: &PluginExecutionContext,
        current_state: &Value,
        command: Option<&PluginCommand>,
    ) -> Result<PluginExecutionResult, PluginError> {
        execute_sensor_cluster(binding, context, current_state, command, "simple-detection")
    }
}
