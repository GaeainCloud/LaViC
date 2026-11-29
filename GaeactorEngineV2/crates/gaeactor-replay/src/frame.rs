use gaeactor_transmit::{TransmissionChannel, TransmissionEnvelope};
use serde::{Deserialize, Serialize};
use serde_json::Value;

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct DeltaFrame {
    pub frame_index: u64,
    pub channel: TransmissionChannel,
    pub simid: Option<String>,
    pub payload: Value,
}

impl DeltaFrame {
    pub fn from_envelope(frame_index: u64, envelope: &TransmissionEnvelope) -> Self {
        Self {
            frame_index,
            channel: envelope.channel,
            simid: envelope.simid.clone(),
            payload: envelope.payload.clone(),
        }
    }
}
