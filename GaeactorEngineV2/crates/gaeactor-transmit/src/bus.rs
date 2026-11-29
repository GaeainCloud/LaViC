use std::sync::{Arc, RwLock};

use crate::{TransmissionAdapter, TransmissionChannel, TransmissionEnvelope};

#[derive(Default)]
struct TransmissionBusState {
    messages: Vec<TransmissionEnvelope>,
    adapters: Vec<Arc<dyn TransmissionAdapter>>,
}

#[derive(Clone, Default)]
pub struct SharedTransmissionBus {
    inner: Arc<RwLock<TransmissionBusState>>,
}

impl SharedTransmissionBus {
    pub fn new() -> Self {
        Self::default()
    }

    pub fn attach_adapter(&self, adapter: Arc<dyn TransmissionAdapter>) {
        self.inner
            .write()
            .expect("transmission bus poisoned")
            .adapters
            .push(adapter);
    }

    pub fn adapter_count(&self) -> usize {
        self.inner
            .read()
            .expect("transmission bus poisoned")
            .adapters
            .len()
    }

    pub fn publish(&self, message: TransmissionEnvelope) {
        let adapters = {
            let mut state = self.inner.write().expect("transmission bus poisoned");
            state.messages.push(message.clone());
            state.adapters.clone()
        };

        for adapter in adapters {
            adapter.publish(&message);
        }
    }

    pub fn snapshot(&self) -> Vec<TransmissionEnvelope> {
        self.inner
            .read()
            .expect("transmission bus poisoned")
            .messages
            .clone()
    }

    pub fn latest_by_channel(&self, channel: TransmissionChannel) -> Option<TransmissionEnvelope> {
        self.inner
            .read()
            .expect("transmission bus poisoned")
            .messages
            .iter()
            .rev()
            .find(|message| message.channel == channel)
            .cloned()
    }

    pub fn total_messages(&self) -> usize {
        self.inner
            .read()
            .expect("transmission bus poisoned")
            .messages
            .len()
    }
}

impl std::fmt::Debug for SharedTransmissionBus {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        let state = self.inner.read().expect("transmission bus poisoned");
        f.debug_struct("SharedTransmissionBus")
            .field("message_count", &state.messages.len())
            .field("adapter_count", &state.adapters.len())
            .finish()
    }
}
