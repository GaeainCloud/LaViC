use crate::TransmissionEnvelope;

pub trait TransmissionAdapter: Send + Sync {
    fn publish(&self, _message: &TransmissionEnvelope) {}
}
