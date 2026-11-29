use gaeactor_model_sdk::{
    PluginBinding, PluginCommand, PluginError, PluginExecutionContext, PluginExecutionResult,
};
use serde_json::{Value, json};

#[derive(Debug, Clone, Copy)]
pub enum PropagatorFormula {
    P2p,
    Radar,
}

pub fn initialize_propagator_state(
    binding: &PluginBinding,
    formula: &str,
) -> Result<Value, PluginError> {
    Ok(json!({
        "formula": formula,
        "settings": binding.settings.clone(),
        "tickCount": 0,
        "lastTimestampMs": Value::Null,
        "lastCommand": Value::Null,
        "lastLossDb": Value::Null,
        "lastReceivedPowerWatts": Value::Null,
    }))
}

pub fn execute_propagator(
    binding: &PluginBinding,
    context: &PluginExecutionContext,
    current_state: &Value,
    command: Option<&PluginCommand>,
    formula: PropagatorFormula,
) -> Result<PluginExecutionResult, PluginError> {
    let mut state = current_state.clone();
    let tick_count = state
        .get("tickCount")
        .and_then(Value::as_u64)
        .unwrap_or_default()
        + 1;
    state["tickCount"] = json!(tick_count);
    state["entityId"] = json!(context.entity_id);
    state["entityKind"] = json!(context.entity_kind);
    state["lastTimestampMs"] = json!(context.timestamp_ms);
    state["deltaSeconds"] = json!(context.delta_seconds);

    let params = command
        .map(|command| &command.params)
        .unwrap_or(&binding.settings);
    let frequency_hz = read_f64(params, &["frequencyHz", "freqHz", "frqmean"])
        .or_else(|| read_f64(&binding.settings, &["frequencyHz", "freqHz", "frqmean"]))
        .unwrap_or(1.0e9);
    let distance_km = read_f64(params, &["distanceKm", "rangeKm", "distKm"])
        .or_else(|| {
            let tx_lon = read_f64(params, &["txLon", "transmitterLon", "sourceLon"])?;
            let tx_lat = read_f64(params, &["txLat", "transmitterLat", "sourceLat"])?;
            let rx_lon = read_f64(params, &["rxLon", "receiverLon", "targetLon"])?;
            let rx_lat = read_f64(params, &["rxLat", "receiverLat", "targetLat"])?;
            Some(haversine_km(tx_lon, tx_lat, rx_lon, rx_lat))
        })
        .unwrap_or(1.0e-9);
    let tx_power_watts = read_f64(params, &["txPowerWatts", "powerWatts", "pwr_watts"])
        .or_else(|| {
            read_f64(
                &binding.settings,
                &["txPowerWatts", "powerWatts", "pwr_watts"],
            )
        })
        .unwrap_or(0.0);
    let rcs = read_f64(params, &["rcs", "rcsSquareMeters"])
        .or_else(|| read_f64(&binding.settings, &["rcs", "rcsSquareMeters"]))
        .unwrap_or(1.0);
    let loss_db = match formula {
        PropagatorFormula::P2p => p2p_loss_db(frequency_hz, distance_km),
        PropagatorFormula::Radar => radar_loss_db(frequency_hz, distance_km, rcs),
    };
    let received_power = tx_power_watts.max(0.0) * 10.0_f64.powf(loss_db / -10.0);

    if let Some(command) = command {
        state["lastCommand"] = serde_json::to_value(command).unwrap_or(Value::Null);
    }
    state["lastFrequencyHz"] = json!(frequency_hz);
    state["lastDistanceKm"] = json!(distance_km);
    state["lastLossDb"] = json!(loss_db);
    state["lastReceivedPowerWatts"] = json!(received_power);

    Ok(PluginExecutionResult {
        state,
        emitted_events: vec![json!({
            "type": "propagator_tick",
            "plugin": binding.plugin_name,
            "keyword": binding.plugin_keyword,
            "frequencyHz": frequency_hz,
            "distanceKm": distance_km,
            "lossDb": loss_db,
            "receivedPowerWatts": received_power,
            "tickCount": tick_count,
        })],
        diagnostics: vec!["propagator tick completed".to_string()],
    })
}

fn p2p_loss_db(frequency_hz: f64, distance_km: f64) -> f64 {
    let frequency_mhz = frequency_hz.max(1.0e-10) / 1.0e6;
    32.45 + 20.0 * frequency_mhz.log10() + 20.0 * distance_km.max(1.0e-9).log10()
}

fn radar_loss_db(frequency_hz: f64, distance_km: f64, rcs: f64) -> f64 {
    let frequency_mhz = frequency_hz.max(1.0e-10) / 1.0e6;
    103.4 + 20.0 * frequency_mhz.log10() + 40.0 * distance_km.max(1.0e-9).log10()
        - 10.0 * rcs.max(1.0e-12).log10()
}

fn haversine_km(lng1: f64, lat1: f64, lng2: f64, lat2: f64) -> f64 {
    let dlat = (lat2 - lat1).to_radians();
    let dlng = (lng2 - lng1).to_radians();
    let lat1 = lat1.to_radians();
    let lat2 = lat2.to_radians();
    let a = (dlat / 2.0).sin().powi(2) + lat1.cos() * lat2.cos() * (dlng / 2.0).sin().powi(2);
    let c = 2.0 * a.sqrt().atan2((1.0 - a).sqrt());
    6371.0 * c
}

fn read_f64(value: &Value, keys: &[&str]) -> Option<f64> {
    keys.iter().find_map(|key| {
        value.get(*key).and_then(|item| match item {
            Value::Number(number) => number.as_f64(),
            Value::String(text) => text.trim().parse().ok(),
            _ => None,
        })
    })
}
