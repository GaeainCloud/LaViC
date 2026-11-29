pub trait SensorPlugin: Send + Sync {
    fn sensor_kind(&self) -> &'static str;
}
