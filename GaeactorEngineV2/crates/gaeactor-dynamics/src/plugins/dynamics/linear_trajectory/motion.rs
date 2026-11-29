use serde::{Deserialize, Serialize};
use serde_json::{Value, json};

use crate::common::{EntityKinematics, deserialize_or_default, kinematics_from_settings};

const ROUTE_KEY: &str = "linear_route_points";
const ELAPSED_KEY: &str = "linear_elapsed_seconds";
const SEGMENT_INDEX_KEY: &str = "linear_segment_index";
const ROUTE_COMPLETE_KEY: &str = "linear_route_complete";

#[derive(Debug, Clone, Serialize, Deserialize)]
struct RoutePoint {
    position: [f64; 3],
    time_seconds: f64,
}

pub(crate) fn initialize_linear_trajectory_state(
    entity_id: &str,
    settings: &Value,
) -> EntityKinematics {
    let mut state = kinematics_from_settings(entity_id, settings);
    let route = extract_route(settings);
    if let Some(first) = route.first() {
        state.position_meters = first.position;
    }
    if route.len() >= 2 {
        apply_segment_state(&mut state, &route[0], &route[1], 0.0, 0);
    } else {
        state.velocity_mps = [0.0, 0.0, 0.0];
        state.scalar_speed_mps = Some(0.0);
        state
            .metadata
            .insert(SEGMENT_INDEX_KEY.to_string(), json!(0usize));
    }
    store_route(&mut state, &route);
    state
        .metadata
        .insert(ELAPSED_KEY.to_string(), json!(0.0f64));
    state
        .metadata
        .insert(ROUTE_COMPLETE_KEY.to_string(), json!(route.len() <= 1));
    state
}

pub(crate) fn step_linear_trajectory(
    entity_id: &str,
    settings: &Value,
    current_state: &Value,
    delta_seconds: f64,
) -> EntityKinematics {
    let mut state = deserialize_or_default(current_state, entity_id);
    state.entity_id = entity_id.to_string();

    let route = current_route(&state).unwrap_or_else(|| extract_route(settings));
    if route.is_empty() {
        state.velocity_mps = [0.0, 0.0, 0.0];
        state.scalar_speed_mps = Some(0.0);
        return state;
    }

    let elapsed = state
        .metadata
        .get(ELAPSED_KEY)
        .and_then(Value::as_f64)
        .unwrap_or(0.0)
        + delta_seconds.max(0.0);

    if route.len() == 1 {
        state.position_meters = route[0].position;
        state.velocity_mps = [0.0, 0.0, 0.0];
        state.scalar_speed_mps = Some(0.0);
        state
            .metadata
            .insert(SEGMENT_INDEX_KEY.to_string(), json!(0usize));
        state
            .metadata
            .insert(ROUTE_COMPLETE_KEY.to_string(), json!(true));
    } else if elapsed
        >= route
            .last()
            .map(|point| point.time_seconds)
            .unwrap_or_default()
    {
        state.position_meters = route.last().map(|point| point.position).unwrap_or([0.0; 3]);
        state.velocity_mps = [0.0, 0.0, 0.0];
        state.scalar_speed_mps = Some(0.0);
        if let Some(last_index) = route.len().checked_sub(2) {
            state
                .metadata
                .insert(SEGMENT_INDEX_KEY.to_string(), json!(last_index));
        }
        state
            .metadata
            .insert(ROUTE_COMPLETE_KEY.to_string(), json!(true));
    } else {
        for (index, window) in route.windows(2).enumerate() {
            let start = &window[0];
            let end = &window[1];
            if elapsed <= end.time_seconds {
                let segment_duration = (end.time_seconds - start.time_seconds).max(1e-6);
                let local_elapsed = (elapsed - start.time_seconds).max(0.0);
                let alpha = (local_elapsed / segment_duration).clamp(0.0, 1.0);
                apply_segment_state(&mut state, start, end, alpha, index);
                state
                    .metadata
                    .insert(ROUTE_COMPLETE_KEY.to_string(), json!(false));
                break;
            }
        }
    }

    store_route(&mut state, &route);
    state
        .metadata
        .insert(ELAPSED_KEY.to_string(), json!(elapsed));
    state
}

fn extract_route(settings: &Value) -> Vec<RoutePoint> {
    let Some(groups) = settings.get("waypoints").and_then(Value::as_array) else {
        return Vec::new();
    };

    let mut route = Vec::new();
    let mut last_time = 0.0;

    for group in groups {
        if let Some(points) = group.get("wps").and_then(Value::as_array) {
            for point in points {
                let Some(core) = point.get("wpsCore").and_then(Value::as_array) else {
                    continue;
                };
                if core.len() < 2 {
                    continue;
                }

                let lon = core.first().and_then(Value::as_f64).unwrap_or_default();
                let lat = core.get(1).and_then(Value::as_f64).unwrap_or_default();
                let hgt = core.get(2).and_then(Value::as_f64).unwrap_or_default();
                let raw_time = core
                    .get(4)
                    .and_then(Value::as_f64)
                    .unwrap_or(last_time + 10.0);
                let time_seconds = if route.is_empty() {
                    raw_time.max(0.0)
                } else {
                    raw_time.max(last_time + 1.0)
                };
                last_time = time_seconds;

                route.push(RoutePoint {
                    position: [lon, lat, hgt],
                    time_seconds,
                });
            }
        }
    }

    route
}

fn current_route(state: &EntityKinematics) -> Option<Vec<RoutePoint>> {
    state
        .metadata
        .get(ROUTE_KEY)
        .cloned()
        .and_then(|value| serde_json::from_value(value).ok())
}

fn store_route(state: &mut EntityKinematics, route: &[RoutePoint]) {
    state.metadata.insert(
        ROUTE_KEY.to_string(),
        serde_json::to_value(route).unwrap_or(Value::Null),
    );
}

fn apply_segment_state(
    state: &mut EntityKinematics,
    start: &RoutePoint,
    end: &RoutePoint,
    alpha: f64,
    segment_index: usize,
) {
    let duration = (end.time_seconds - start.time_seconds).max(1e-6);
    let velocity = [
        (end.position[0] - start.position[0]) / duration,
        (end.position[1] - start.position[1]) / duration,
        (end.position[2] - start.position[2]) / duration,
    ];
    state.position_meters = [
        lerp(start.position[0], end.position[0], alpha),
        lerp(start.position[1], end.position[1], alpha),
        lerp(start.position[2], end.position[2], alpha),
    ];
    state.velocity_mps = velocity;
    let horizontal_speed = (velocity[0].powi(2) + velocity[1].powi(2)).sqrt();
    state.scalar_speed_mps = Some(horizontal_speed);
    if horizontal_speed > 1e-9 {
        state.attitude_deg[2] = velocity[1].atan2(velocity[0]).to_degrees();
    }
    state
        .metadata
        .insert(SEGMENT_INDEX_KEY.to_string(), json!(segment_index));
}

fn lerp(start: f64, end: f64, alpha: f64) -> f64 {
    start + (end - start) * alpha
}
