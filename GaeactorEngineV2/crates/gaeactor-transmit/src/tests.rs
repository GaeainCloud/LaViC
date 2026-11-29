use std::sync::{Arc, Mutex};

use serde_json::json;

use crate::{
    SharedTransmissionBus, TransmissionAdapter, TransmissionChannel, TransmissionEnvelope,
};

#[derive(Default)]
struct CollectingAdapter {
    messages: Mutex<Vec<TransmissionEnvelope>>,
}

impl TransmissionAdapter for CollectingAdapter {
    fn publish(&self, message: &TransmissionEnvelope) {
        self.messages
            .lock()
            .expect("collector poisoned")
            .push(message.clone());
    }
}

#[test]
fn bus_publishes_messages_to_attached_adapters() {
    let bus = SharedTransmissionBus::new();
    let adapter = Arc::new(CollectingAdapter::default());
    bus.attach_adapter(adapter.clone());

    bus.publish(TransmissionEnvelope::new(
        TransmissionChannel::RuntimeState,
        Some("sim-1".to_string()),
        json!({"status": "running"}),
    ));

    assert_eq!(bus.adapter_count(), 1);
    assert_eq!(bus.total_messages(), 1);
    assert_eq!(
        adapter.messages.lock().expect("collector poisoned").len(),
        1
    );
}

#[test]
fn bus_tracks_latest_message_by_channel() {
    let bus = SharedTransmissionBus::new();

    bus.publish(TransmissionEnvelope::new(
        TransmissionChannel::EventStream,
        Some("sim-1".to_string()),
        json!({"event": 1}),
    ));
    bus.publish(TransmissionEnvelope::new(
        TransmissionChannel::EventStream,
        Some("sim-1".to_string()),
        json!({"event": 2}),
    ));

    let latest = bus
        .latest_by_channel(TransmissionChannel::EventStream)
        .expect("latest event should exist");
    assert_eq!(latest.payload["event"], 2);
    assert_eq!(TransmissionChannel::EventStream.label(), "event_stream");
}
