use crate::common::EntityKinematics;

pub(crate) fn step_landing(
    state: &mut EntityKinematics,
    delta_seconds: f64,
    arrest_accel_mps2: f64,
) {
    let elapsed = state
        .metadata
        .get("carrier_phase_elapsed_s")
        .and_then(serde_json::Value::as_f64)
        .unwrap_or(0.0)
        + delta_seconds;
    let speed =
        (state.scalar_speed_mps.unwrap_or(0.0) + arrest_accel_mps2 * delta_seconds).max(0.0);
    state.scalar_speed_mps = Some(speed);
    state.velocity_mps = [speed, 0.0, 0.0];
    state.position_meters[0] += speed * delta_seconds;
    state.position_meters[2] = 0.0;
    state.metadata.insert(
        "carrier_phase_elapsed_s".to_string(),
        serde_json::json!(elapsed),
    );

    if speed <= f64::EPSILON {
        state
            .metadata
            .insert("carrier_phase".to_string(), serde_json::json!("stopped"));
    }
}
