use serde_json::json;

use crate::{EventBatch, EventFilter, EventMetadata, SimulationEvent};

#[test]
fn event_batch_tracks_count_and_latest_event() {
    let mut batch = EventBatch::default();
    batch.append(
        "experiment_started",
        Some("sim-1".to_string()),
        json!({"status": "running"}),
    );
    batch.append(
        "review_loaded",
        Some("sim-1".to_string()),
        json!({"size": 32}),
    );

    assert_eq!(batch.count(), 2);
    assert_eq!(
        batch
            .latest()
            .expect("latest event should exist")
            .event_type,
        "review_loaded"
    );
}

#[test]
fn events_have_stable_unique_ids_inside_same_millisecond() {
    let first = SimulationEvent::new_at(
        "sensor.add",
        Some("sim-1".to_string()),
        json!({"entityId": "a"}),
        42,
        1,
        EventMetadata::default(),
    );
    let second = SimulationEvent::new_at(
        "sensor.add",
        Some("sim-1".to_string()),
        json!({"entityId": "b"}),
        42,
        2,
        EventMetadata::default(),
    );

    assert_ne!(first.event_id, second.event_id);
    assert!(first.sequence_id < second.sequence_id);
    assert_eq!(first.event_id, "evt-42-1");
}

#[test]
fn metadata_preserves_source_correlation_causation_and_tags() {
    let event = SimulationEvent::new_at(
        "ooda.effect_applied",
        Some("sim-1".to_string()),
        json!({"effect": "reflection"}),
        100,
        7,
        EventMetadata::default(),
    )
    .source("runtime")
    .correlate("corr-1")
    .caused_by("evt-100-6")
    .tagged("agentId", "observer");

    assert_eq!(event.metadata.source.as_deref(), Some("runtime"));
    assert_eq!(event.metadata.correlation_id.as_deref(), Some("corr-1"));
    assert_eq!(event.metadata.causation_id.as_deref(), Some("evt-100-6"));
    assert_eq!(
        event.metadata.tags.get("agentId").map(String::as_str),
        Some("observer")
    );
}

#[test]
fn event_filter_supports_type_prefix_suffix_sim_tag_and_sequence() {
    let mut batch = EventBatch::default();
    batch.push(
        SimulationEvent::new_at(
            "experiment_started",
            Some("sim-1".to_string()),
            json!({}),
            10,
            1,
            EventMetadata::default(),
        )
        .tagged("phase", "setup"),
    );
    batch.push(
        SimulationEvent::new_at(
            "sensor.add",
            Some("sim-1".to_string()),
            json!({"entityId": "target"}),
            20,
            2,
            EventMetadata::default(),
        )
        .tagged("agentId", "observer"),
    );
    batch.push(SimulationEvent::new_at(
        "environment.updated",
        Some("sim-2".to_string()),
        json!({}),
        30,
        3,
        EventMetadata::default(),
    ));
    batch.push(SimulationEvent::new_at(
        "action.applied",
        Some("sim-1".to_string()),
        json!({}),
        40,
        4,
        EventMetadata::default(),
    ));

    let sensor_events = batch.query(&EventFilter::default().event_type_prefix("sensor."));
    assert_eq!(sensor_events.len(), 1);
    assert_eq!(sensor_events[0].event_type, "sensor.add");

    let updated_events = batch.query(&EventFilter::default().event_type_suffix(".updated"));
    assert_eq!(updated_events.len(), 1);
    assert_eq!(updated_events[0].simid.as_deref(), Some("sim-2"));

    let sim_one_runtime_events = batch.query(
        &EventFilter::default()
            .simid("sim-1")
            .sequence_range(Some(2), Some(4)),
    );
    assert_eq!(sim_one_runtime_events.len(), 2);

    let observer_events = batch.query(&EventFilter::default().tag("agentId", "observer"));
    assert_eq!(observer_events.len(), 1);
    assert_eq!(observer_events[0].sequence_id, 2);
}

#[test]
fn event_pages_are_newest_first_and_clamp_page_bounds() {
    let mut batch = EventBatch::default();
    for sequence in 1..=5 {
        batch.push(SimulationEvent::new_at(
            if sequence % 2 == 0 {
                "sensor.update"
            } else {
                "action.applied"
            },
            Some("sim-1".to_string()),
            json!({"sequence": sequence}),
            100 + sequence,
            sequence,
            EventMetadata::default(),
        ));
    }

    let page = batch.page(&EventFilter::default().event_type_prefix("sensor."), 1, 1);
    assert_eq!(page.total_events, 2);
    assert_eq!(page.total_pages, 2);
    assert_eq!(page.events[0].sequence_id, 4);

    let clamped = batch.page(&EventFilter::default().event_type_prefix("sensor."), 99, 1);
    assert_eq!(clamped.page, 2);
    assert_eq!(clamped.events[0].sequence_id, 2);
}

#[test]
fn deserialized_batches_still_query_correctly_after_rebuild() {
    let mut batch = EventBatch::default();
    batch.push(
        SimulationEvent::new_at(
            "sensor.add",
            Some("sim-1".to_string()),
            json!({}),
            10,
            1,
            EventMetadata::default(),
        )
        .tagged("agentId", "observer"),
    );
    batch.push(SimulationEvent::new_at(
        "action.applied",
        Some("sim-1".to_string()),
        json!({}),
        20,
        2,
        EventMetadata::default(),
    ));

    let encoded = serde_json::to_string(&batch).expect("batch should serialize");
    let mut decoded: EventBatch = serde_json::from_str(&encoded).expect("batch should deserialize");

    let fallback_query = decoded.query(&EventFilter::default().event_type("sensor.add"));
    assert_eq!(fallback_query.len(), 1);

    decoded.rebuild_indexes();
    let indexed_query = decoded.query(&EventFilter::default().tag("agentId", "observer"));
    assert_eq!(indexed_query.len(), 1);
    assert_eq!(indexed_query[0].event_type, "sensor.add");
}
