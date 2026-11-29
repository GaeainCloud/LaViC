use std::collections::{BTreeMap, BTreeSet};

use serde::{Deserialize, Serialize};
use serde_json::Value;

use crate::{EventMetadata, SimulationEvent};

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct EventBatch {
    pub events: Vec<SimulationEvent>,
    #[serde(skip)]
    type_index: BTreeMap<String, Vec<usize>>,
    #[serde(skip)]
    sim_index: BTreeMap<String, Vec<usize>>,
    #[serde(skip)]
    tag_index: BTreeMap<(String, String), Vec<usize>>,
    #[serde(skip)]
    indexed_len: usize,
}

#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct EventFilter {
    pub simid: Option<String>,
    pub event_types: BTreeSet<String>,
    pub event_type_prefixes: Vec<String>,
    pub event_type_suffixes: Vec<String>,
    pub min_sequence_id: Option<u64>,
    pub max_sequence_id: Option<u64>,
    pub since_timestamp_ms: Option<u64>,
    pub until_timestamp_ms: Option<u64>,
    pub tags: BTreeMap<String, String>,
}

#[derive(Debug, Clone, PartialEq)]
pub struct EventPage {
    pub total_events: usize,
    pub total_pages: usize,
    pub page: usize,
    pub page_size: usize,
    pub events: Vec<SimulationEvent>,
}

impl EventBatch {
    pub fn append(
        &mut self,
        event_type: impl Into<String>,
        simid: Option<String>,
        payload: Value,
    ) -> SimulationEvent {
        self.append_with_metadata(event_type, simid, payload, EventMetadata::default())
    }

    pub fn append_with_metadata(
        &mut self,
        event_type: impl Into<String>,
        simid: Option<String>,
        payload: Value,
        metadata: EventMetadata,
    ) -> SimulationEvent {
        let event = SimulationEvent::with_metadata(event_type, simid, payload, metadata);
        self.push(event.clone());
        event
    }

    pub fn push(&mut self, event: SimulationEvent) {
        self.index_event(self.events.len(), &event);
        self.events.push(event);
        self.indexed_len = self.events.len();
    }

    pub fn count(&self) -> usize {
        self.events.len()
    }

    pub fn latest(&self) -> Option<&SimulationEvent> {
        self.events.last()
    }

    pub fn iter(&self) -> impl Iterator<Item = &SimulationEvent> {
        self.events.iter()
    }

    pub fn recent(&self, limit: usize) -> Vec<SimulationEvent> {
        let limit = limit.min(self.events.len());
        let start = self.events.len().saturating_sub(limit);
        self.events[start..].to_vec()
    }

    pub fn query(&self, filter: &EventFilter) -> Vec<&SimulationEvent> {
        self.candidate_indices(filter)
            .into_iter()
            .filter_map(|index| self.events.get(index))
            .filter(|event| filter.matches(event))
            .collect()
    }

    pub fn page(&self, filter: &EventFilter, page: usize, page_size: usize) -> EventPage {
        self.page_with_order(filter, page, page_size, true)
    }

    pub fn page_with_order(
        &self,
        filter: &EventFilter,
        page: usize,
        page_size: usize,
        newest_first: bool,
    ) -> EventPage {
        let page = page.max(1);
        let page_size = page_size.max(1);
        let mut events = self.query(filter);
        if newest_first {
            events.reverse();
        }

        let total_events = events.len();
        let total_pages = total_events.div_ceil(page_size).max(1);
        let page = page.min(total_pages);
        let start = (page - 1) * page_size;
        let events = events
            .into_iter()
            .skip(start)
            .take(page_size)
            .cloned()
            .collect();

        EventPage {
            total_events,
            total_pages,
            page,
            page_size,
            events,
        }
    }

    pub fn rebuild_indexes(&mut self) {
        self.type_index.clear();
        self.sim_index.clear();
        self.tag_index.clear();
        for index in 0..self.events.len() {
            let event = self.events[index].clone();
            self.index_event(index, &event);
        }
        self.indexed_len = self.events.len();
    }

    fn candidate_indices(&self, filter: &EventFilter) -> Vec<usize> {
        if self.indexed_len != self.events.len() {
            return (0..self.events.len()).collect();
        }

        let mut candidates = BTreeSet::new();
        if !filter.event_types.is_empty()
            && filter.event_type_prefixes.is_empty()
            && filter.event_type_suffixes.is_empty()
        {
            for event_type in &filter.event_types {
                if let Some(indices) = self.type_index.get(event_type) {
                    candidates.extend(indices.iter().copied());
                }
            }
            return candidates.into_iter().collect();
        }

        if let Some(simid) = &filter.simid {
            if let Some(indices) = self.sim_index.get(simid) {
                return indices.clone();
            }
            return Vec::new();
        }

        if let Some((key, value)) = filter.tags.iter().next() {
            if let Some(indices) = self.tag_index.get(&(key.clone(), value.clone())) {
                return indices.clone();
            }
            return Vec::new();
        }

        (0..self.events.len()).collect()
    }

    fn index_event(&mut self, index: usize, event: &SimulationEvent) {
        self.type_index
            .entry(event.event_type.clone())
            .or_default()
            .push(index);
        if let Some(simid) = &event.simid {
            self.sim_index.entry(simid.clone()).or_default().push(index);
        }
        for (key, value) in &event.metadata.tags {
            self.tag_index
                .entry((key.clone(), value.clone()))
                .or_default()
                .push(index);
        }
    }
}

impl EventFilter {
    pub fn simid(mut self, simid: impl Into<String>) -> Self {
        self.simid = Some(simid.into());
        self
    }

    pub fn event_type(mut self, event_type: impl Into<String>) -> Self {
        self.event_types.insert(event_type.into());
        self
    }

    pub fn event_type_prefix(mut self, prefix: impl Into<String>) -> Self {
        self.event_type_prefixes.push(prefix.into());
        self
    }

    pub fn event_type_suffix(mut self, suffix: impl Into<String>) -> Self {
        self.event_type_suffixes.push(suffix.into());
        self
    }

    pub fn sequence_range(mut self, min: Option<u64>, max: Option<u64>) -> Self {
        self.min_sequence_id = min;
        self.max_sequence_id = max;
        self
    }

    pub fn timestamp_range(mut self, since: Option<u64>, until: Option<u64>) -> Self {
        self.since_timestamp_ms = since;
        self.until_timestamp_ms = until;
        self
    }

    pub fn tag(mut self, key: impl Into<String>, value: impl Into<String>) -> Self {
        self.tags.insert(key.into(), value.into());
        self
    }

    fn matches(&self, event: &SimulationEvent) -> bool {
        if let Some(simid) = &self.simid {
            if event.simid.as_deref() != Some(simid.as_str()) {
                return false;
            }
        }
        let has_event_type_selector = !self.event_types.is_empty()
            || !self.event_type_prefixes.is_empty()
            || !self.event_type_suffixes.is_empty();
        if has_event_type_selector {
            let exact_match = self.event_types.contains(&event.event_type);
            let prefix_match = self
                .event_type_prefixes
                .iter()
                .any(|prefix| event.event_type.starts_with(prefix));
            let suffix_match = self
                .event_type_suffixes
                .iter()
                .any(|suffix| event.event_type.ends_with(suffix));
            if !(exact_match || prefix_match || suffix_match) {
                return false;
            }
        }
        if self
            .min_sequence_id
            .is_some_and(|min| event.sequence_id < min)
        {
            return false;
        }
        if self
            .max_sequence_id
            .is_some_and(|max| event.sequence_id > max)
        {
            return false;
        }
        if self
            .since_timestamp_ms
            .is_some_and(|since| event.timestamp_ms < since)
        {
            return false;
        }
        if self
            .until_timestamp_ms
            .is_some_and(|until| event.timestamp_ms > until)
        {
            return false;
        }
        self.tags.iter().all(|(key, value)| {
            event
                .metadata
                .tags
                .get(key)
                .is_some_and(|candidate| candidate == value)
        })
    }
}
