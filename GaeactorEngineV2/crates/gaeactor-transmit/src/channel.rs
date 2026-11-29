use serde::{Deserialize, Serialize};

#[derive(Debug, Clone, Copy, Serialize, Deserialize, PartialEq, Eq)]
pub enum TransmissionChannel {
    RuntimeControl,
    RuntimeState,
    EventStream,
    ReviewStream,
    EvaluationResult,
}

impl TransmissionChannel {
    pub fn label(self) -> &'static str {
        match self {
            TransmissionChannel::RuntimeControl => "runtime_control",
            TransmissionChannel::RuntimeState => "runtime_state",
            TransmissionChannel::EventStream => "event_stream",
            TransmissionChannel::ReviewStream => "review_stream",
            TransmissionChannel::EvaluationResult => "evaluation_result",
        }
    }
}
