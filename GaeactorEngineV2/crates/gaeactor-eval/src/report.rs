use serde::{Deserialize, Serialize};
use serde_json::Value;

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct EvaluationReport {
    pub consensus_params: Vec<Value>,
    pub timestamp: String,
}

impl EvaluationReport {
    pub fn consensus_count(&self) -> usize {
        self.consensus_params.len()
    }
}
