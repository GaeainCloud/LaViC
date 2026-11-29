use serde::{Deserialize, Serialize};

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct SceneDefinition {
    pub scene_id: String,
    pub description: String,
    pub coordinate_reference: String,
}
