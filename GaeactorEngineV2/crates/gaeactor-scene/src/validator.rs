use crate::SceneDefinition;

pub struct SceneValidator;

impl SceneValidator {
    pub fn validate(scene: &SceneDefinition) -> Result<(), String> {
        if scene.scene_id.trim().is_empty() {
            return Err("scene_id must not be empty".to_string());
        }

        if scene.coordinate_reference.trim().is_empty() {
            return Err("coordinate_reference must not be empty".to_string());
        }

        Ok(())
    }
}
