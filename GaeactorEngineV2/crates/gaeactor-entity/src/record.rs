use serde::{Deserialize, Serialize};
use serde_json::Value;

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct EntityRecord {
    pub entity_id: String,
    pub entity_kind: String,
    pub payload: Value,
}
