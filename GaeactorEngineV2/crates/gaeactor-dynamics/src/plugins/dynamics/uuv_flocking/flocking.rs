use crate::common::EntityKinematics;
use serde::{Deserialize, Serialize};
use serde_json::Value;

#[derive(Debug, Clone, Serialize, Deserialize)]
pub(crate) struct FlockingTuning {
    pub separation_weight: f64,
    pub alignment_weight: f64,
    pub cohesion_weight: f64,
    pub neighbor_radius_m: f64,
    pub max_speed_mps: f64,
}

impl Default for FlockingTuning {
    fn default() -> Self {
        Self {
            separation_weight: 0.35,
            alignment_weight: 1.2,
            cohesion_weight: 1.6,
            neighbor_radius_m: 300.0,
            max_speed_mps: 12.0,
        }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub(crate) struct NeighborSample {
    pub position_meters: [f64; 3],
    pub velocity_mps: [f64; 3],
}

pub(crate) fn load_flocking_tuning(settings: &Value) -> FlockingTuning {
    FlockingTuning {
        separation_weight: settings
            .get("separation_weight")
            .and_then(Value::as_f64)
            .unwrap_or(0.35),
        alignment_weight: settings
            .get("alignment_weight")
            .and_then(Value::as_f64)
            .unwrap_or(1.2),
        cohesion_weight: settings
            .get("cohesion_weight")
            .and_then(Value::as_f64)
            .unwrap_or(1.6),
        neighbor_radius_m: settings
            .get("neighbor_radius_m")
            .and_then(Value::as_f64)
            .unwrap_or(300.0),
        max_speed_mps: settings
            .get("max_speed")
            .and_then(Value::as_f64)
            .unwrap_or(12.0),
    }
}

pub(crate) fn step_agent_with_neighbors(
    state: &mut EntityKinematics,
    neighbors: &[NeighborSample],
    tuning: &FlockingTuning,
    delta_seconds: f64,
) {
    let mut separation = [0.0; 3];
    let mut alignment = [0.0; 3];
    let mut cohesion_center = [0.0; 3];
    let mut count = 0.0;

    for neighbor in neighbors {
        let offset = subtract(neighbor.position_meters, state.position_meters);
        let distance = norm(offset);
        if distance < 1e-6 || distance > tuning.neighbor_radius_m {
            continue;
        }

        count += 1.0;
        let away = scale(offset, -1.0 / distance.max(1e-6));
        separation = add(separation, scale(away, 1.0 / distance.max(1.0)));
        alignment = add(alignment, neighbor.velocity_mps);
        cohesion_center = add(cohesion_center, neighbor.position_meters);
    }

    if count > 0.0 {
        alignment = scale(alignment, 1.0 / count);
        alignment = subtract(alignment, state.velocity_mps);
        cohesion_center = scale(cohesion_center, 1.0 / count);
    }
    let cohesion = if count > 0.0 {
        subtract(cohesion_center, state.position_meters)
    } else {
        [0.0; 3]
    };

    let desired_velocity = add(
        add(
            scale(
                normalize(separation),
                tuning.separation_weight * tuning.max_speed_mps,
            ),
            scale(
                normalize(alignment),
                tuning.alignment_weight * tuning.max_speed_mps,
            ),
        ),
        scale(
            normalize(cohesion),
            tuning.cohesion_weight * tuning.max_speed_mps,
        ),
    );
    let blend = (0.9 * delta_seconds).clamp(0.0, 1.0);
    state.velocity_mps = add(
        scale(state.velocity_mps, 1.0 - blend),
        scale(desired_velocity, blend),
    );
    let speed = norm(state.velocity_mps).clamp(0.0, tuning.max_speed_mps);
    if speed > 1e-6 {
        state.velocity_mps = scale(normalize(state.velocity_mps), speed);
        state.scalar_speed_mps = Some(speed);
    }
    for axis in 0..3 {
        state.position_meters[axis] += state.velocity_mps[axis] * delta_seconds;
    }
}

#[cfg(test)]
pub(crate) fn step_swarm(
    states: &mut [EntityKinematics],
    tuning: &FlockingTuning,
    delta_seconds: f64,
) {
    let original = states.to_vec();
    for (index, state) in states.iter_mut().enumerate() {
        let neighbors = original
            .iter()
            .enumerate()
            .filter(|(other_index, _)| *other_index != index)
            .map(|(_, other)| NeighborSample {
                position_meters: other.position_meters,
                velocity_mps: other.velocity_mps,
            })
            .collect::<Vec<_>>();
        step_agent_with_neighbors(state, &neighbors, tuning, delta_seconds);
    }
}

fn norm(vector: [f64; 3]) -> f64 {
    (vector[0].powi(2) + vector[1].powi(2) + vector[2].powi(2)).sqrt()
}

fn normalize(vector: [f64; 3]) -> [f64; 3] {
    let magnitude = norm(vector);
    if magnitude < 1e-6 {
        [0.0; 3]
    } else {
        scale(vector, 1.0 / magnitude)
    }
}

fn scale(vector: [f64; 3], scalar: f64) -> [f64; 3] {
    [vector[0] * scalar, vector[1] * scalar, vector[2] * scalar]
}

fn add(lhs: [f64; 3], rhs: [f64; 3]) -> [f64; 3] {
    [lhs[0] + rhs[0], lhs[1] + rhs[1], lhs[2] + rhs[2]]
}

fn subtract(lhs: [f64; 3], rhs: [f64; 3]) -> [f64; 3] {
    [lhs[0] - rhs[0], lhs[1] - rhs[1], lhs[2] - rhs[2]]
}
