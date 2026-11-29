use serde::{Deserialize, Serialize};

#[derive(Debug, Clone, Copy, Serialize, Deserialize, PartialEq, Eq)]
pub enum FieldLayerKind {
    Wind,
    Temperature,
    Humidity,
    Terrain,
    Buildings,
    Fuel,
    Smoke,
    FireIntensity,
}
