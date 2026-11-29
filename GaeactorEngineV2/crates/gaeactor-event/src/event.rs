use std::{
    collections::BTreeMap,
    sync::atomic::{AtomicU64, Ordering},
    time::{SystemTime, UNIX_EPOCH},
};

use serde::{Deserialize, Serialize};
use serde_json::Value;

static EVENT_SEQUENCE: AtomicU64 = AtomicU64::new(1);

#[derive(Debug, Clone, Serialize, Deserialize, Default, PartialEq)]
#[serde(rename_all = "camelCase")]
pub struct EventMetadata {
    #[serde(default)]
    pub source: Option<String>,
    #[serde(default)]
    pub correlation_id: Option<String>,
    #[serde(default)]
    pub causation_id: Option<String>,
    #[serde(default)]
    pub tags: BTreeMap<String, String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, PartialEq)]
#[serde(rename_all = "camelCase")]
pub struct SimulationEvent {
    pub event_id: String,
    pub event_type: String,
    pub simid: Option<String>,
    pub payload: Value,
    #[serde(default)]
    pub sequence_id: u64,
    pub timestamp_ms: u64,
    #[serde(default)]
    pub metadata: EventMetadata,
}

impl SimulationEvent {
    pub fn new(event_type: impl Into<String>, simid: Option<String>, payload: Value) -> Self {
        Self::with_metadata(event_type, simid, payload, EventMetadata::default())
    }

    pub fn with_metadata(
        event_type: impl Into<String>,
        simid: Option<String>,
        payload: Value,
        metadata: EventMetadata,
    ) -> Self {
        let timestamp_ms = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .unwrap_or_default()
            .as_millis() as u64;
        let sequence_id = EVENT_SEQUENCE.fetch_add(1, Ordering::Relaxed);

        Self::new_at(
            event_type,
            simid,
            payload,
            timestamp_ms,
            sequence_id,
            metadata,
        )
    }

    pub fn new_at(
        event_type: impl Into<String>,
        simid: Option<String>,
        payload: Value,
        timestamp_ms: u64,
        sequence_id: u64,
        metadata: EventMetadata,
    ) -> Self {
        let event_type = event_type.into();

        Self {
            event_id: format!("evt-{timestamp_ms}-{sequence_id}"),
            event_type,
            simid,
            payload,
            sequence_id,
            timestamp_ms,
            metadata,
        }
    }

    pub fn source(mut self, source: impl Into<String>) -> Self {
        self.metadata.source = Some(source.into());
        self
    }

    pub fn correlate(mut self, correlation_id: impl Into<String>) -> Self {
        self.metadata.correlation_id = Some(correlation_id.into());
        self
    }

    pub fn caused_by(mut self, causation_id: impl Into<String>) -> Self {
        self.metadata.causation_id = Some(causation_id.into());
        self
    }

    pub fn tagged(mut self, key: impl Into<String>, value: impl Into<String>) -> Self {
        self.metadata.tags.insert(key.into(), value.into());
        self
    }
}
