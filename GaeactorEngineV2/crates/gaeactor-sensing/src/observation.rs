use serde::{Deserialize, Serialize};

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct Observation {
    pub sensor_id: String,
    pub target_id: String,
    pub confidence: f64,
    pub visibility_penalty: f64,
}

impl Observation {
    pub fn effective_confidence(&self) -> f64 {
        (self.confidence - self.visibility_penalty).max(0.0)
    }
}
