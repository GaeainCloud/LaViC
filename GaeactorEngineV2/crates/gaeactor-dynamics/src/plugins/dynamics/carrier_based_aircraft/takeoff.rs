use crate::common::EntityKinematics;

pub(crate) fn step_takeoff(
    state: &mut EntityKinematics,
    delta_seconds: f64,
    catapult_accel_mps2: f64,
    launch_duration_s: f64,
    launch_vertical_speed_mps: f64,
) {
    let elapsed = state
        .metadata
        .get("carrier_phase_elapsed_s")
        .and_then(serde_json::Value::as_f64)
        .unwrap_or(0.0)
        + delta_seconds;
    let speed = state.scalar_speed_mps.unwrap_or(0.0) + catapult_accel_mps2 * delta_seconds;
    state.scalar_speed_mps = Some(speed);
    state.velocity_mps = [speed, 0.0, 0.0];
    state.position_meters[0] += speed * delta_seconds;
    state.metadata.insert(
        "carrier_phase_elapsed_s".to_string(),
        serde_json::json!(elapsed),
    );

    if elapsed >= launch_duration_s {
        state.velocity_mps[2] = launch_vertical_speed_mps;
        state.position_meters[2] += launch_vertical_speed_mps * delta_seconds;
        state
            .metadata
            .insert("carrier_phase".to_string(), serde_json::json!("cruise"));
    }
}
