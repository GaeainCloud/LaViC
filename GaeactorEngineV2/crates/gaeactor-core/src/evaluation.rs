use serde::{Deserialize, Serialize};
use serde_json::Value;

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct EvaluationPlanCommand {
    pub payload: Value,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct EvaluationResult {
    pub consensus_params: Vec<Value>,
    pub timestamp: String,
}

impl Default for EvaluationResult {
    fn default() -> Self {
        Self {
            consensus_params: Vec::new(),
            timestamp: "1970-01-01T00:00:00Z".to_string(),
        }
    }
}
