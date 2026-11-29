use serde::{Deserialize, Serialize};
use serde_json::Value;

use crate::TransmissionChannel;

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct TransmissionEnvelope {
    pub channel: TransmissionChannel,
    pub simid: Option<String>,
    pub payload: Value,
}

impl TransmissionEnvelope {
    pub fn new(channel: TransmissionChannel, simid: Option<String>, payload: Value) -> Self {
        Self {
            channel,
            simid,
            payload,
        }
    }
}
