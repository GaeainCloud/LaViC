use std::collections::{BTreeMap, BTreeSet};

use serde_json::{Value, json};

use crate::spatial::{PROPAGATOR_FSPPGTL_P2P, power_after_loss, propagation_loss_db};

const DEFAULT_COMM_TX_POWER_WATTS: f64 = 50_000.0;
const DEFAULT_COMM_RX_THRESHOLD_WATTS: f64 = 1.0e-15;
const DEFAULT_COMM_FREQUENCY_HZ: f64 = 1.0e9;
const DEFAULT_COMM_BANDWIDTH_HZ: f64 = 20.0e6;
const DEFAULT_COMM_RANGE_KM: f64 = 1_000.0;

#[derive(Debug, Clone, PartialEq)]
pub(crate) struct CommunicationEndpoint {
    pub(crate) agent_id: String,
    pub(crate) stack_id: String,
    pub(crate) usage: String,
    pub(crate) center_lng: f64,
    pub(crate) center_lat: f64,
    pub(crate) frequency_hz: f64,
    pub(crate) bandwidth_hz: f64,
    pub(crate) tx_power_watts: f64,
    pub(crate) min_received_power_watts: f64,
    pub(crate) propagator_model: u32,
    pub(crate) max_range_km: f64,
    pub(crate) send_enabled: bool,
    pub(crate) receive_enabled: bool,
}

#[derive(Debug, Clone, PartialEq)]
pub(crate) struct CommunicationLinkEvaluation {
    pub(crate) source_agent_id: String,
    pub(crate) target_agent_id: String,
    pub(crate) source_stack_id: String,
    pub(crate) target_stack_id: String,
    pub(crate) delivered: bool,
    pub(crate) blocked: bool,
    pub(crate) reason: Option<String>,
    pub(crate) range_km: f64,
    pub(crate) path_loss_db: f64,
    pub(crate) received_power_watts: f64,
    pub(crate) min_received_power_watts: f64,
    pub(crate) frequency_hz: f64,
    pub(crate) bandwidth_hz: f64,
}

#[derive(Debug, Clone, Default)]
pub(crate) struct CommunicationIndex {
    endpoints_by_agent: BTreeMap<String, Vec<CommunicationEndpoint>>,
}

impl CommunicationIndex {
    pub(crate) fn clear(&mut self) {
        self.endpoints_by_agent.clear();
    }

    pub(crate) fn register_endpoint(&mut self, endpoint: CommunicationEndpoint) {
        self.endpoints_by_agent
            .entry(endpoint.agent_id.clone())
            .or_default()
            .push(endpoint);
    }

    pub(crate) fn evaluate_delivery(
        &self,
        source_agent_id: &str,
        target_agent_id: &str,
        blocked_agents: &BTreeSet<String>,
    ) -> CommunicationLinkEvaluation {
        let Some(source_endpoints) = self.endpoints_by_agent.get(source_agent_id) else {
            return missing_endpoint_evaluation(
                source_agent_id,
                target_agent_id,
                "source_endpoint_missing",
            );
        };
        let Some(target_endpoints) = self.endpoints_by_agent.get(target_agent_id) else {
            return missing_endpoint_evaluation(
                source_agent_id,
                target_agent_id,
                "target_endpoint_missing",
            );
        };

        let mut best: Option<CommunicationLinkEvaluation> = None;
        for source in source_endpoints {
            if !source.send_enabled {
                continue;
            }
            for target in target_endpoints {
                if !target.receive_enabled || !frequency_overlaps(source, target) {
                    continue;
                }
                let blocked = blocked_agents.contains(target_agent_id);
                let range_km = haversine_km(
                    source.center_lng,
                    source.center_lat,
                    target.center_lng,
                    target.center_lat,
                );
                let max_range_km = source.max_range_km.min(target.max_range_km);
                let path_loss_db = propagation_loss_db(
                    source.propagator_model,
                    source.frequency_hz,
                    range_km,
                    1.0,
                );
                let received_power_watts = power_after_loss(source.tx_power_watts, path_loss_db);
                let min_received_power_watts = target.min_received_power_watts;
                let mut delivered = received_power_watts >= min_received_power_watts
                    && range_km <= max_range_km
                    && !blocked;
                let reason = if blocked {
                    delivered = false;
                    Some("communication_link_suppressed".to_string())
                } else if range_km > max_range_km {
                    Some("range_exceeded".to_string())
                } else if received_power_watts < min_received_power_watts {
                    Some("received_power_below_threshold".to_string())
                } else {
                    None
                };

                let evaluation = CommunicationLinkEvaluation {
                    source_agent_id: source_agent_id.to_string(),
                    target_agent_id: target_agent_id.to_string(),
                    source_stack_id: source.stack_id.clone(),
                    target_stack_id: target.stack_id.clone(),
                    delivered,
                    blocked,
                    reason,
                    range_km,
                    path_loss_db,
                    received_power_watts,
                    min_received_power_watts,
                    frequency_hz: source.frequency_hz,
                    bandwidth_hz: source.bandwidth_hz.min(target.bandwidth_hz),
                };
                if better_evaluation(&evaluation, best.as_ref()) {
                    best = Some(evaluation);
                }
            }
        }

        best.unwrap_or_else(|| {
            missing_endpoint_evaluation(source_agent_id, target_agent_id, "compatible_link_missing")
        })
    }
}

impl CommunicationLinkEvaluation {
    pub(crate) fn to_payload(&self) -> Value {
        json!({
            "sourceAgentId": self.source_agent_id,
            "targetAgentId": self.target_agent_id,
            "sourceStackId": self.source_stack_id,
            "targetStackId": self.target_stack_id,
            "delivered": self.delivered,
            "blocked": self.blocked,
            "reason": self.reason,
            "rangeKm": self.range_km,
            "pathLossDb": self.path_loss_db,
            "receivedPowerWatts": self.received_power_watts,
            "minReceivedPowerWatts": self.min_received_power_watts,
            "frequencyHz": self.frequency_hz,
            "bandwidthHz": self.bandwidth_hz,
        })
    }
}

pub(crate) fn communication_endpoints_from_payload(
    agent_id: &str,
    payload: &Value,
    center_lng: f64,
    center_lat: f64,
) -> Vec<CommunicationEndpoint> {
    payload
        .get("commStackConfig")
        .and_then(|config| config.get("commStacks"))
        .and_then(Value::as_array)
        .into_iter()
        .flatten()
        .enumerate()
        .filter_map(|(index, stack)| {
            endpoint_from_stack(agent_id, stack, center_lng, center_lat, index)
        })
        .collect()
}

fn endpoint_from_stack(
    agent_id: &str,
    stack: &Value,
    center_lng: f64,
    center_lat: f64,
    index: usize,
) -> Option<CommunicationEndpoint> {
    let stack_id = extract_string(stack, &["commStackKey", "stackId", "id"])
        .unwrap_or_else(|| format!("{agent_id}::comm-stack-{index}"));
    let physics = stack.get("physics").unwrap_or(stack);
    let usage = extract_string(stack, &["usage"]).unwrap_or_else(|| "General".to_string());
    let wavesndrcv = extract_i32(physics, &["wavesndrcv"]).unwrap_or(2);
    let phyconf = extract_i32(stack, &["phyconf"]).unwrap_or(1);
    if phyconf == 0 {
        return None;
    }

    Some(CommunicationEndpoint {
        agent_id: agent_id.to_string(),
        stack_id,
        usage,
        center_lng,
        center_lat,
        frequency_hz: scaled_frequency_hz(
            extract_f64(physics, &["frqmean", "frequencyHz", "freqHz"])
                .unwrap_or(DEFAULT_COMM_FREQUENCY_HZ),
            extract_i32(physics, &["wavescale", "frqscale", "frequencyScale"]).unwrap_or(0),
        ),
        bandwidth_hz: scaled_frequency_hz(
            extract_f64(physics, &["frqvarn", "bandwidthHz", "freqVarHz"])
                .unwrap_or(DEFAULT_COMM_BANDWIDTH_HZ),
            extract_i32(physics, &["wavescale", "frqscale", "frequencyScale"]).unwrap_or(0),
        )
        .max(1.0),
        tx_power_watts: positive_or_default(
            extract_f64(physics, &["pwr_watts", "txPowerWatts", "powerWatts"]),
            DEFAULT_COMM_TX_POWER_WATTS,
        ),
        min_received_power_watts: positive_or_default(
            extract_f64(
                physics,
                &[
                    "min_received_power_watts",
                    "minReceivedPowerWatts",
                    "rxThresholdWatts",
                ],
            ),
            DEFAULT_COMM_RX_THRESHOLD_WATTS,
        ),
        propagator_model: extract_i32(physics, &["ppgt_mdl", "propagatorModel"])
            .and_then(|value| u32::try_from(value).ok())
            .unwrap_or(PROPAGATOR_FSPPGTL_P2P),
        max_range_km: positive_or_default(
            extract_f64(physics, &["rangeKm", "maxRangeKm", "radiusKm"]),
            DEFAULT_COMM_RANGE_KM,
        ),
        send_enabled: matches!(wavesndrcv, 0 | 2 | 3),
        receive_enabled: matches!(wavesndrcv, 1..=3),
    })
}

fn missing_endpoint_evaluation(
    source_agent_id: &str,
    target_agent_id: &str,
    reason: &str,
) -> CommunicationLinkEvaluation {
    CommunicationLinkEvaluation {
        source_agent_id: source_agent_id.to_string(),
        target_agent_id: target_agent_id.to_string(),
        source_stack_id: String::new(),
        target_stack_id: String::new(),
        delivered: false,
        blocked: reason == "communication_link_suppressed",
        reason: Some(reason.to_string()),
        range_km: 0.0,
        path_loss_db: 0.0,
        received_power_watts: 0.0,
        min_received_power_watts: DEFAULT_COMM_RX_THRESHOLD_WATTS,
        frequency_hz: DEFAULT_COMM_FREQUENCY_HZ,
        bandwidth_hz: DEFAULT_COMM_BANDWIDTH_HZ,
    }
}

fn better_evaluation(
    candidate: &CommunicationLinkEvaluation,
    current: Option<&CommunicationLinkEvaluation>,
) -> bool {
    let Some(current) = current else {
        return true;
    };
    candidate.delivered && !current.delivered
        || candidate.delivered == current.delivered
            && candidate.received_power_watts > current.received_power_watts
}

fn frequency_overlaps(left: &CommunicationEndpoint, right: &CommunicationEndpoint) -> bool {
    let left_half = left.bandwidth_hz / 2.0;
    let right_half = right.bandwidth_hz / 2.0;
    let left_min = left.frequency_hz - left_half;
    let left_max = left.frequency_hz + left_half;
    let right_min = right.frequency_hz - right_half;
    let right_max = right.frequency_hz + right_half;
    left_max >= right_min && right_max >= left_min
}

fn positive_or_default(value: Option<f64>, default: f64) -> f64 {
    value
        .filter(|item| item.is_finite() && *item > 0.0)
        .unwrap_or(default)
}

fn scaled_frequency_hz(value: f64, scale: i32) -> f64 {
    if !value.is_finite() {
        return DEFAULT_COMM_FREQUENCY_HZ;
    }
    let multiplier = match scale {
        1 => 1.0e3,
        2 => 1.0e6,
        3 => 1.0e9,
        4 => 1.0e12,
        5 => 1.0e15,
        _ => 1.0e6,
    };
    (value * multiplier).max(1.0)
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

fn extract_string(value: &Value, keys: &[&str]) -> Option<String> {
    keys.iter().find_map(|key| {
        value.get(*key).and_then(|item| match item {
            Value::String(text) => Some(text.clone()),
            Value::Number(number) => Some(number.to_string()),
            Value::Bool(flag) => Some(flag.to_string()),
            _ => None,
        })
    })
}

fn extract_i32(value: &Value, keys: &[&str]) -> Option<i32> {
    keys.iter().find_map(|key| {
        value.get(*key).and_then(|item| match item {
            Value::Number(number) => number.as_i64().and_then(|raw| i32::try_from(raw).ok()),
            Value::String(text) => text.parse::<i32>().ok(),
            _ => None,
        })
    })
}

fn extract_f64(value: &Value, keys: &[&str]) -> Option<f64> {
    keys.iter().find_map(|key| {
        value.get(*key).and_then(|item| match item {
            Value::Number(number) => number.as_f64(),
            Value::String(text) => text.parse::<f64>().ok(),
            _ => None,
        })
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn compatible_comm_stacks_deliver_with_link_budget() {
        let mut index = CommunicationIndex::default();
        let source = endpoint("source", 120.0, 30.0, 1000.0, 20.0, 10_000.0);
        let target = endpoint("target", 120.1, 30.0, 1000.0, 20.0, 10_000.0);
        index.register_endpoint(source);
        index.register_endpoint(target);

        let delivery = index.evaluate_delivery("source", "target", &BTreeSet::new());

        assert!(delivery.delivered);
        assert!(!delivery.blocked);
        assert!(delivery.received_power_watts >= delivery.min_received_power_watts);
    }

    #[test]
    fn incompatible_frequency_or_range_blocks_delivery() {
        let mut index = CommunicationIndex::default();
        let mut source = endpoint("source", 120.0, 30.0, 1000.0, 1.0, 10_000.0);
        source.max_range_km = 1.0;
        let target = endpoint("target", 121.0, 30.0, 1100.0, 1.0, 10_000.0);
        index.register_endpoint(source);
        index.register_endpoint(target);

        let delivery = index.evaluate_delivery("source", "target", &BTreeSet::new());

        assert!(!delivery.delivered);
        assert_eq!(delivery.reason.as_deref(), Some("compatible_link_missing"));
    }

    #[test]
    fn suppressed_target_blocks_otherwise_reachable_delivery() {
        let mut index = CommunicationIndex::default();
        index.register_endpoint(endpoint("source", 120.0, 30.0, 1000.0, 20.0, 10_000.0));
        index.register_endpoint(endpoint("target", 120.1, 30.0, 1000.0, 20.0, 10_000.0));
        let blocked_agents = BTreeSet::from(["target".to_string()]);

        let delivery = index.evaluate_delivery("source", "target", &blocked_agents);

        assert!(!delivery.delivered);
        assert!(delivery.blocked);
        assert_eq!(
            delivery.reason.as_deref(),
            Some("communication_link_suppressed")
        );
    }

    #[test]
    fn endpoints_are_extracted_from_legacy_comm_stack_config() {
        let payload = json!({
            "commStackConfig": {
                "commStacks": [{
                    "commStackKey": "stack-1",
                    "usage": "General",
                    "physics": {
                        "frqmean": 1000,
                        "frqvarn": 20,
                        "wavescale": 0,
                        "wavesndrcv": 2,
                        "pwr_watts": 0
                    }
                }]
            }
        });

        let endpoints = communication_endpoints_from_payload("agent", &payload, 120.0, 30.0);

        assert_eq!(endpoints.len(), 1);
        assert_eq!(endpoints[0].stack_id, "stack-1");
        assert_eq!(endpoints[0].frequency_hz, 1.0e9);
        assert!(endpoints[0].tx_power_watts > 0.0);
    }

    fn endpoint(
        agent_id: &str,
        lng: f64,
        lat: f64,
        frequency_mhz: f64,
        bandwidth_mhz: f64,
        power_watts: f64,
    ) -> CommunicationEndpoint {
        CommunicationEndpoint {
            agent_id: agent_id.to_string(),
            stack_id: format!("{agent_id}-stack"),
            usage: "General".to_string(),
            center_lng: lng,
            center_lat: lat,
            frequency_hz: frequency_mhz * 1.0e6,
            bandwidth_hz: bandwidth_mhz * 1.0e6,
            tx_power_watts: power_watts,
            min_received_power_watts: DEFAULT_COMM_RX_THRESHOLD_WATTS,
            propagator_model: PROPAGATOR_FSPPGTL_P2P,
            max_range_km: DEFAULT_COMM_RANGE_KM,
            send_enabled: true,
            receive_enabled: true,
        }
    }
}
