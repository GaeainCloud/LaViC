use crate::SensorPlugin;

#[derive(Debug, Default)]
pub struct OpticalSensorPlugin;

impl SensorPlugin for OpticalSensorPlugin {
    fn sensor_kind(&self) -> &'static str {
        "optical"
    }
}
