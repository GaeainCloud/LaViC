use crate::{SceneDefinition, SceneValidator};

#[test]
fn validator_rejects_missing_scene_id() {
    let err = SceneValidator::validate(&SceneDefinition {
        scene_id: String::new(),
        description: "demo".to_string(),
        coordinate_reference: "EPSG:4326".to_string(),
    })
    .expect_err("validator should reject empty scene id");

    assert_eq!(err, "scene_id must not be empty");
}

#[test]
fn validator_accepts_basic_scene_definition() {
    SceneValidator::validate(&SceneDefinition {
        scene_id: "scene-alpha".to_string(),
        description: "demo".to_string(),
        coordinate_reference: "EPSG:4326".to_string(),
    })
    .expect("validator should accept basic scene");
}
