use gaeactor_scene::{SceneDefinition, SceneValidator, UnitPolicy};
use serde_json::Value;

#[derive(Debug, Clone)]
pub(crate) struct ExperimentSceneConfig {
    pub(crate) scene_definition: SceneDefinition,
    pub(crate) unit_policy: UnitPolicy,
}

pub(crate) fn resolve_experiment_scene_config(
    payload: &Value,
    active_sim_id: Option<&str>,
) -> Result<ExperimentSceneConfig, String> {
    let scene_definition = SceneDefinition {
        scene_id: first_string(
            payload,
            &[
                "sceneId",
                "scene_id",
                "sceneSig",
                "scene_sig",
                "expId",
                "experimentId",
                "simid",
                "scene.sceneId",
                "scene.scene_id",
                "scene.sceneSig",
                "sceneConfig.sceneId",
                "sceneConfig.scene_id",
                "sceneDefinition.sceneId",
                "sceneDefinition.scene_id",
            ],
        )
        .or_else(|| active_sim_id.map(str::to_string))
        .unwrap_or_else(|| "default-scene".to_string()),
        description: first_string(
            payload,
            &[
                "description",
                "sceneDescription",
                "desc",
                "scene.description",
                "sceneConfig.description",
                "sceneDefinition.description",
            ],
        )
        .unwrap_or_default(),
        coordinate_reference: first_string(
            payload,
            &[
                "coordinateReference",
                "coordinate_reference",
                "crs",
                "coordRef",
                "scene.coordinateReference",
                "scene.coordinate_reference",
                "sceneConfig.coordinateReference",
                "sceneDefinition.coordinateReference",
            ],
        )
        .unwrap_or_else(|| "EPSG:4326".to_string()),
    };
    SceneValidator::validate(&scene_definition)?;

    let unit_policy = UnitPolicy {
        distance_unit: first_string(
            payload,
            &[
                "distanceUnit",
                "distance_unit",
                "unitPolicy.distanceUnit",
                "unitPolicy.distance_unit",
                "scene.unitPolicy.distanceUnit",
                "sceneConfig.unitPolicy.distanceUnit",
            ],
        )
        .unwrap_or_else(|| "meter".to_string()),
        angle_unit: first_string(
            payload,
            &[
                "angleUnit",
                "angle_unit",
                "unitPolicy.angleUnit",
                "unitPolicy.angle_unit",
                "scene.unitPolicy.angleUnit",
                "sceneConfig.unitPolicy.angleUnit",
            ],
        )
        .unwrap_or_else(|| "degree".to_string()),
        velocity_unit: first_string(
            payload,
            &[
                "velocityUnit",
                "velocity_unit",
                "unitPolicy.velocityUnit",
                "unitPolicy.velocity_unit",
                "scene.unitPolicy.velocityUnit",
                "sceneConfig.unitPolicy.velocityUnit",
            ],
        )
        .unwrap_or_else(|| "meter_per_second".to_string()),
    };

    Ok(ExperimentSceneConfig {
        scene_definition,
        unit_policy,
    })
}

fn first_string(payload: &Value, paths: &[&str]) -> Option<String> {
    paths
        .iter()
        .find_map(|path| lookup_path(payload, path))
        .and_then(normalize_scalar)
}

fn lookup_path<'a>(payload: &'a Value, path: &str) -> Option<&'a Value> {
    let mut current = payload;
    for segment in path.split('.') {
        current = current.get(segment)?;
    }
    Some(current)
}

fn normalize_scalar(value: &Value) -> Option<String> {
    let normalized = match value {
        Value::String(raw) => raw.trim().to_string(),
        Value::Number(raw) => raw.to_string(),
        Value::Bool(raw) => raw.to_string(),
        _ => return None,
    };

    if normalized.is_empty() {
        None
    } else {
        Some(normalized)
    }
}
