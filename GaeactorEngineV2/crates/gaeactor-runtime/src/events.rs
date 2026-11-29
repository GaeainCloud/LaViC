use gaeactor_transmit::{TransmissionChannel, TransmissionEnvelope};
use serde_json::{Value, json};

use crate::{
    snapshot::{build_runtime_snapshot, runtime_snapshot_payload},
    state::{SharedSimulationRuntime, SimulationState},
};

impl SharedSimulationRuntime {
    pub(crate) fn publish_message(
        state: &mut SimulationState,
        channel: TransmissionChannel,
        simid: Option<String>,
        payload: Value,
    ) {
        let envelope = TransmissionEnvelope::new(channel, simid, payload);
        state.replay_recorder.push_envelope(&envelope);
        state
            .review_session
            .set_total_frames(state.replay_recorder.frame_count());
        state.transmission_bus.publish(envelope);
    }

    pub(crate) fn latest_runtime_state_payload(&self) -> Option<Value> {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .transmission_bus
            .latest_by_channel(TransmissionChannel::RuntimeState)
            .map(|message| message.payload)
    }

    pub(crate) fn publish_runtime_state(state: &mut SimulationState) {
        let snapshot = build_runtime_snapshot(state);
        let payload = runtime_snapshot_payload(&snapshot);

        Self::publish_message(
            state,
            TransmissionChannel::RuntimeState,
            state.active_sim_id.clone(),
            payload,
        );
    }

    pub(crate) fn push_event(
        state: &mut SimulationState,
        event_type: &str,
        simid: Option<String>,
        payload: Value,
    ) {
        let event = state
            .event_log
            .append(event_type.to_string(), simid.clone(), payload.clone());
        Self::publish_message(
            state,
            TransmissionChannel::EventStream,
            simid,
            json!({
                "eventId": event.event_id,
                "eventType": event.event_type,
                "sequenceId": event.sequence_id,
                "timestampMs": event.timestamp_ms,
                "metadata": event.metadata,
                "payload": payload,
            }),
        );
    }
}
