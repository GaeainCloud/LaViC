use serde::{Deserialize, Serialize};

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct UnitPolicy {
    pub distance_unit: String,
    pub angle_unit: String,
    pub velocity_unit: String,
}
