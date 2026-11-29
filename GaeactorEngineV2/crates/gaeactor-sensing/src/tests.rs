use crate::{Observation, OpticalSensorPlugin, SensorPlugin};

#[test]
fn observation_effective_confidence_is_clamped() {
    let observation = Observation {
        sensor_id: "sensor-1".to_string(),
        target_id: "target-1".to_string(),
        confidence: 0.6,
        visibility_penalty: 0.8,
    };

    assert_eq!(observation.effective_confidence(), 0.0);
}

#[test]
fn optical_plugin_reports_sensor_kind() {
    let plugin = OpticalSensorPlugin;
    assert_eq!(plugin.sensor_kind(), "optical");
}
