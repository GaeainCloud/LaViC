use std::collections::{BTreeMap, BTreeSet};

use gaeactor_core::{ScriptCoverageSnapshot, UnsupportedScriptSnapshot};
use gaeactor_entity::EntityCatalog;
use serde_json::{Value, json};

use crate::{
    action_template::ActionTemplate,
    spatial::SpatialEvent,
    state::{SimulationState, SmdEffectState},
};

#[derive(Debug, Clone, Default)]
pub(crate) struct ScriptInventory {
    pub(crate) action_total: usize,
    pub(crate) ooda_total: usize,
    pub(crate) doctrine_action_total: usize,
    pub(crate) supported: usize,
    pub(crate) unsupported_items: Vec<UnsupportedScriptItem>,
    unsupported_keys: BTreeSet<String>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub(crate) struct UnsupportedScriptItem {
    pub(crate) script_id: Option<String>,
    pub(crate) agent_id: Option<String>,
    pub(crate) agent_key: Option<String>,
    pub(crate) keyword: Option<String>,
    pub(crate) script_type: String,
    pub(crate) reason: String,
}

#[derive(Debug, Clone, Default)]
pub(crate) struct DoctrineActionInvocation {
    pub(crate) doctrine_sig: Option<String>,
    pub(crate) doctrine_keyword: Option<String>,
    pub(crate) doctrine_name: Option<String>,
    pub(crate) owner_agent_id: Option<String>,
    pub(crate) subject: Option<String>,
    pub(crate) action_keyword: String,
    pub(crate) time_offset: i32,
    pub(crate) raw_input_var: Option<String>,
    pub(crate) input_var: Value,
    pub(crate) resolved_agent_id: Option<String>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub(crate) enum OodaEffectKind {
    ReflectionSensingMedia,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub(crate) struct OodaScriptTemplate {
    pub(crate) script_id: Option<String>,
    pub(crate) script_name: Option<String>,
    pub(crate) usage_filter: Option<i32>,
    pub(crate) effect_kind: OodaEffectKind,
}

impl ScriptInventory {
    pub(crate) fn snapshot(&self) -> ScriptCoverageSnapshot {
        ScriptCoverageSnapshot {
            total: self.action_total + self.ooda_total + self.doctrine_action_total,
            action_total: self.action_total,
            ooda_total: self.ooda_total,
            doctrine_action_total: self.doctrine_action_total,
            supported: self.supported,
            unsupported: self.unsupported_items.len(),
            unsupported_items: self
                .unsupported_items
                .iter()
                .map(|item| UnsupportedScriptSnapshot {
                    script_id: item.script_id.clone(),
                    agent_id: item.agent_id.clone(),
                    agent_key: item.agent_key.clone(),
                    keyword: item.keyword.clone(),
                    script_type: item.script_type.clone(),
                    reason: item.reason.clone(),
                })
                .collect(),
        }
    }

    fn push_supported(&mut self) {
        self.supported += 1;
    }

    fn push_unsupported(&mut self, item: UnsupportedScriptItem) {
        let key = format!(
            "{}|{}|{}|{}|{}|{}",
            item.script_type,
            item.script_id.as_deref().unwrap_or_default(),
            item.agent_id.as_deref().unwrap_or_default(),
            item.agent_key.as_deref().unwrap_or_default(),
            item.keyword.as_deref().unwrap_or_default(),
            item.reason
        );
        if self.unsupported_keys.insert(key) {
            self.unsupported_items.push(item);
        }
    }
}

pub(crate) fn rebuild_script_inventory(state: &mut SimulationState) {
    state.script_inventory = build_script_inventory(
        &state.entity_catalog,
        state.doctrine_catalog.as_slice(),
        &state.design_action_catalog,
    );
}

pub(crate) fn build_design_ooda_catalog(
    entity_catalog: &EntityCatalog,
) -> BTreeMap<String, Vec<OodaScriptTemplate>> {
    let mut catalog = BTreeMap::new();

    for entity in &entity_catalog.entities {
        let scripts = extract_ooda_templates(&entity.payload);
        if !scripts.is_empty() {
            catalog.insert(entity.entity_kind.clone(), scripts);
        }
    }

    catalog
}

pub(crate) fn build_runtime_ooda_catalog(
    runtime_entity_catalog: &EntityCatalog,
    design_ooda_catalog: &BTreeMap<String, Vec<OodaScriptTemplate>>,
) -> BTreeMap<String, Vec<OodaScriptTemplate>> {
    let mut catalog = BTreeMap::new();

    for entity in &runtime_entity_catalog.entities {
        if let Some(scripts) = design_ooda_catalog.get(&entity.entity_kind) {
            catalog.insert(entity.entity_id.clone(), scripts.clone());
        }
    }

    catalog
}

pub(crate) fn build_script_inventory(
    entity_catalog: &EntityCatalog,
    doctrines: &[Value],
    action_catalog: &std::collections::BTreeMap<
        String,
        std::collections::BTreeMap<String, ActionTemplate>,
    >,
) -> ScriptInventory {
    let mut inventory = ScriptInventory::default();

    for entity in &entity_catalog.entities {
        for action in script_array(&entity.payload, &["axns", "actions"]) {
            inventory.action_total += 1;
            let keyword = extract_string(&action, &["axnKeyword", "keyword", "action"]);
            let script_id = extract_string(&action, &["scriptId", "id"]);
            let action_type_ooda = extract_string(&action, &["actionTypeOODA"]);
            let raw_script = string_array(action.get("axnScript"));
            let template = keyword
                .as_ref()
                .and_then(|value| action_catalog.get(&entity.entity_kind)?.get(value));

            if template.is_some_and(is_supported_action_template)
                || keyword
                    .as_deref()
                    .is_some_and(is_supported_typed_action_keyword)
                || action_type_ooda
                    .as_deref()
                    .is_some_and(is_supported_action_type_ooda)
                || raw_script.iter().any(|line| line.contains("dyn_set_mode("))
            {
                inventory.push_supported();
            } else {
                inventory.push_unsupported(UnsupportedScriptItem {
                    script_id,
                    agent_id: Some(entity.entity_id.clone()),
                    agent_key: Some(entity.entity_kind.clone()),
                    keyword,
                    script_type: "action".to_string(),
                    reason: "unsupported_action_pattern".to_string(),
                });
            }
        }

        for ooda in script_array(&entity.payload, &["oodas"]) {
            if ooda
                .get("oodaActivated")
                .and_then(Value::as_bool)
                .is_some_and(|activated| !activated)
            {
                continue;
            }

            inventory.ooda_total += 1;
            if classify_ooda_effect(&ooda).is_some() {
                inventory.push_supported();
            } else {
                inventory.push_unsupported(UnsupportedScriptItem {
                    script_id: extract_string(&ooda, &["scriptId", "id"]),
                    agent_id: Some(entity.entity_id.clone()),
                    agent_key: Some(entity.entity_kind.clone()),
                    keyword: extract_string(&ooda, &["oodaNameI18n", "oodaName", "name"]),
                    script_type: "ooda".to_string(),
                    reason: "unsupported_ooda_pattern".to_string(),
                });
            }
        }
    }

    for doctrine in doctrines {
        for invocation in doctrine_action_invocations_from_item(doctrine) {
            inventory.doctrine_action_total += 1;
            if is_supported_typed_action_keyword(&invocation.action_keyword) {
                inventory.push_supported();
            } else {
                inventory.push_unsupported(UnsupportedScriptItem {
                    script_id: invocation.doctrine_sig.clone(),
                    agent_id: invocation.resolved_agent_id.clone(),
                    agent_key: None,
                    keyword: Some(invocation.action_keyword),
                    script_type: "doctrine_action".to_string(),
                    reason: "unsupported_doctrine_action".to_string(),
                });
            }
        }
    }

    inventory
}

pub(crate) fn ooda_effect_events_for_spatial_event(
    state: &mut SimulationState,
    spatial_event: &SpatialEvent,
    cycle_count: u64,
    source_position: Value,
    target_position: Value,
) -> Vec<(String, Value)> {
    let Some(owner_agent_id) = resolve_sensor_owner(state, &spatial_event.sensor_id) else {
        return Vec::new();
    };
    let Some(scripts) = state.runtime_ooda_catalog.get(&owner_agent_id).cloned() else {
        return Vec::new();
    };

    let mut events = Vec::new();
    for script in scripts {
        let base = json!({
            "ownerAgentId": owner_agent_id,
            "observedEntityId": spatial_event.entity_id,
            "sensorId": spatial_event.sensor_id,
            "sourceEventType": spatial_event.event_type,
            "cycleCount": cycle_count,
            "scriptId": script.script_id,
            "scriptName": script.script_name,
            "usageFilter": script.usage_filter,
            "sourcePosition": source_position,
            "targetPosition": target_position,
        });
        events.push(("ooda.triggered".to_string(), base.clone()));

        match script.effect_kind {
            OodaEffectKind::ReflectionSensingMedia => {
                events.extend(reflection_sensing_media_effects(
                    &mut state.smd_effects,
                    &base,
                    &owner_agent_id,
                    &spatial_event.entity_id,
                    &spatial_event.sensor_id,
                    script.script_id.as_deref(),
                    &spatial_event.event_type,
                ));
            }
        }
    }

    events
}

pub(crate) fn doctrine_items(payload: &Value) -> Vec<Value> {
    payload
        .get("doctrines")
        .and_then(Value::as_array)
        .or_else(|| {
            payload
                .get("doctrinesDto")
                .and_then(|dto| dto.get("doctrines"))
                .and_then(Value::as_array)
        })
        .or_else(|| payload.as_array())
        .cloned()
        .unwrap_or_default()
}

pub(crate) fn doctrine_action_invocations(payload: &Value) -> Vec<DoctrineActionInvocation> {
    doctrine_items(payload)
        .iter()
        .flat_map(doctrine_action_invocations_from_item)
        .collect()
}

fn doctrine_action_invocations_from_item(doctrine: &Value) -> Vec<DoctrineActionInvocation> {
    let doctrine_sig = extract_string(
        doctrine,
        &["doctSignature", "doctrineSig", "signature", "id"],
    );
    let doctrine_keyword = extract_string(doctrine, &["doctKeyword", "doctrineKeyword", "keyword"]);
    let doctrine_name = extract_string(doctrine, &["doctNameI18n", "doctName", "name"]);
    let owner_agent_id = extract_string(doctrine, &["doctOwnerAgentId", "ownerAgentId", "agentId"]);
    let mut invocations = Vec::new();

    for action_group in doctrine
        .get("doctActions")
        .and_then(Value::as_array)
        .into_iter()
        .flatten()
    {
        for action in action_group
            .get("handlingAgentActions")
            .and_then(Value::as_array)
            .into_iter()
            .flatten()
        {
            let Some(action_keyword) = extract_string(action, &["keyword", "axnKeyword", "action"])
            else {
                continue;
            };
            let subject = extract_string(action, &["subject"]);
            let resolved_agent_id =
                resolve_action_agent_id(owner_agent_id.as_deref(), subject.as_deref());
            let raw_input_var = extract_string(action, &["inputVar"]);
            let input_var = raw_input_var
                .as_deref()
                .and_then(|raw| serde_json::from_str::<Value>(raw).ok())
                .unwrap_or(Value::Null);

            invocations.push(DoctrineActionInvocation {
                doctrine_sig: doctrine_sig.clone(),
                doctrine_keyword: doctrine_keyword.clone(),
                doctrine_name: doctrine_name.clone(),
                owner_agent_id: owner_agent_id.clone(),
                subject,
                action_keyword,
                time_offset: extract_i32(action, &["timeOffset"]).unwrap_or_default(),
                raw_input_var,
                input_var,
                resolved_agent_id,
            });
        }
    }

    invocations
}

fn extract_ooda_templates(payload: &Value) -> Vec<OodaScriptTemplate> {
    script_array(payload, &["oodas"])
        .into_iter()
        .filter(|ooda| {
            !ooda
                .get("oodaActivated")
                .and_then(Value::as_bool)
                .is_some_and(|activated| !activated)
        })
        .filter_map(|ooda| {
            let effect_kind = classify_ooda_effect(&ooda)?;
            Some(OodaScriptTemplate {
                script_id: extract_string(&ooda, &["scriptId", "id"]),
                script_name: extract_string(&ooda, &["oodaNameI18n", "oodaName", "name"]),
                usage_filter: extract_i32(&ooda, &["oodaUsageFilter"]),
                effect_kind,
            })
        })
        .collect()
}

fn classify_ooda_effect(ooda: &Value) -> Option<OodaEffectKind> {
    let raw_script = string_array(ooda.get("oodaScript"));
    let references_event = raw_script.iter().any(|line| line.contains("Agent.event"));
    let references_smd = raw_script
        .iter()
        .any(|line| line.contains("smd_") || line.contains(".smd_"));

    if references_event && references_smd {
        Some(OodaEffectKind::ReflectionSensingMedia)
    } else {
        None
    }
}

fn resolve_sensor_owner(state: &SimulationState, sensor_id: &str) -> Option<String> {
    state
        .runtime_entity_catalog
        .entities
        .iter()
        .find(|entity| {
            sensor_ids_from_payload(&entity.payload)
                .iter()
                .any(|candidate| candidate == sensor_id)
        })
        .map(|entity| entity.entity_id.clone())
}

fn sensor_ids_from_payload(payload: &Value) -> Vec<String> {
    let mut ids = Vec::new();

    if let Some(media) = payload.get("sensingMedias").and_then(Value::as_array) {
        ids.extend(
            media
                .iter()
                .filter_map(|item| extract_string(item, &["sensingMediaId", "fldid", "fieldId"])),
        );
    }

    if let Some(fields) = payload.get("fldmds").and_then(Value::as_array) {
        for field in fields {
            if let Some(medias) = field.get("smds").and_then(Value::as_array) {
                ids.extend(medias.iter().filter_map(|item| {
                    extract_string(item, &["fldid", "sensingMediaId", "fieldId"])
                }));
            }
        }
    }

    ids.sort();
    ids.dedup();
    ids
}

fn reflection_sensing_media_effects(
    active_effects: &mut BTreeSet<SmdEffectState>,
    base: &Value,
    owner_agent_id: &str,
    observed_entity_id: &str,
    sensor_id: &str,
    script_id: Option<&str>,
    source_event_type: &str,
) -> Vec<(String, Value)> {
    let effect_state = SmdEffectState {
        owner_agent_id: owner_agent_id.to_string(),
        observed_entity_id: observed_entity_id.to_string(),
        sensor_id: sensor_id.to_string(),
        script_id: script_id.map(ToString::to_string),
        effect_kind: "reflection_sensing_media".to_string(),
    };
    let mut events = Vec::new();

    match source_event_type {
        "sensor.add" => {
            let created = active_effects.insert(effect_state);
            let mut payload = base.clone();
            payload["effectType"] = json!("reflection_sensing_media");
            payload["created"] = json!(created);
            events.push(("ooda.effect_applied".to_string(), payload.clone()));
            if created {
                events.push(("smd.reflection.created".to_string(), payload.clone()));
            }
            events.push(("smd.reflection.oriented".to_string(), payload));
        }
        "sensor.update" => {
            let created = active_effects.insert(effect_state);
            let mut payload = base.clone();
            payload["effectType"] = json!("reflection_sensing_media");
            payload["updated"] = json!(true);
            payload["created"] = json!(created);
            events.push(("ooda.effect_applied".to_string(), payload.clone()));
            if created {
                events.push(("smd.reflection.created".to_string(), payload.clone()));
            }
            events.push(("smd.reflection.oriented".to_string(), payload));
        }
        "sensor.remove" => {
            let removed = active_effects.remove(&effect_state);
            let mut payload = base.clone();
            payload["effectType"] = json!("reflection_sensing_media");
            payload["removed"] = json!(removed);
            events.push(("ooda.effect_applied".to_string(), payload.clone()));
            if removed {
                events.push(("smd.reflection.recycled".to_string(), payload));
            }
        }
        _ => {}
    }

    events
}

pub(crate) fn resolve_action_agent_id(
    owner_id: Option<&str>,
    subject: Option<&str>,
) -> Option<String> {
    match subject.map(str::trim).filter(|value| !value.is_empty()) {
        None | Some("$$Self") => owner_id.map(ToString::to_string),
        Some(value) if value.starts_with("$$") => None,
        Some(value) => Some(value.to_string()),
    }
}

pub(crate) fn is_supported_typed_action_keyword(keyword: &str) -> bool {
    matches!(
        keyword,
        "Launch"
            | "TargetAllocFollow"
            | "changeStatus"
            | "ShiftNavigation"
            | "UpdateTargets"
            | "GuideTargets"
            | "UpdateRuntimeDistance"
            | "LifeSpanInvalidStopStepClearRes"
            | "Recycle"
            | "exeSuppres"
    )
}

pub(crate) fn typed_action_events(
    action_keyword: &str,
    agent_id: &str,
    source: &str,
    metadata: &Value,
) -> Vec<(String, Value)> {
    let base = json!({
        "source": source,
        "agentId": agent_id,
        "actionKeyword": action_keyword,
        "metadata": metadata,
    });

    match action_keyword {
        "Launch" => {
            let input_var = metadata.get("inputVar").cloned().unwrap_or(Value::Null);
            let params = metadata.get("params").cloned().unwrap_or(Value::Null);
            vec![(
                "agent.launch".to_string(),
                json!({
                    "agentId": agent_id,
                    "launcherId": agent_id,
                    "actionKeyword": action_keyword,
                    "launchRouteKeyword": extract_launch_route_keyword(&input_var),
                    "inputVar": input_var,
                    "actionParams": params,
                    "source": source,
                    "metadata": metadata,
                }),
            )]
        }
        "TargetAllocFollow" => vec![("target.assignment.updated".to_string(), base)],
        "UpdateTargets" => vec![("target.track_updated".to_string(), base)],
        "GuideTargets" => vec![("target.guidance_updated".to_string(), base)],
        "changeStatus" => vec![("agent.status_changed".to_string(), base)],
        "ShiftNavigation" => vec![("agent.navigation_shifted".to_string(), base)],
        "UpdateRuntimeDistance" => vec![("runtime.distance_updated".to_string(), base)],
        "LifeSpanInvalidStopStepClearRes" => vec![("agent.lifecycle_ended".to_string(), base)],
        "Recycle" => vec![("agent.recycled".to_string(), base)],
        "exeSuppres" => vec![("action.suppression_requested".to_string(), base)],
        _ => Vec::new(),
    }
}

fn extract_launch_route_keyword(input_var: &Value) -> Option<String> {
    input_var.as_object().and_then(|object| {
        object.iter().find_map(|(key, value)| {
            if !key.starts_with("LaunchWpk") {
                return None;
            }
            value
                .as_str()
                .map(str::trim)
                .filter(|text| !text.is_empty())
                .map(ToString::to_string)
        })
    })
}

fn is_supported_action_type_ooda(action_type: &str) -> bool {
    matches!(
        action_type,
        "Launch" | "LifeEnd" | "Explode" | "Intercept" | "Suppress" | "Interfere"
    )
}

fn is_supported_action_template(template: &ActionTemplate) -> bool {
    template.dynamics_keyword.is_some()
        || template.mode_index.is_some()
        || is_supported_typed_action_keyword(&template.action_keyword)
        || template
            .action_type_ooda
            .as_deref()
            .is_some_and(is_supported_action_type_ooda)
}

fn script_array(payload: &Value, keys: &[&str]) -> Vec<Value> {
    keys.iter()
        .find_map(|key| payload.get(*key).and_then(Value::as_array))
        .cloned()
        .unwrap_or_default()
}

fn string_array(value: Option<&Value>) -> Vec<String> {
    value
        .and_then(Value::as_array)
        .into_iter()
        .flatten()
        .filter_map(Value::as_str)
        .map(ToString::to_string)
        .collect()
}

pub(crate) fn extract_string(value: &Value, keys: &[&str]) -> Option<String> {
    keys.iter().find_map(|key| {
        value
            .get(*key)
            .and_then(Value::as_str)
            .map(str::trim)
            .filter(|text| !text.is_empty())
            .map(ToString::to_string)
    })
}

pub(crate) fn extract_i32(value: &Value, keys: &[&str]) -> Option<i32> {
    keys.iter().find_map(|key| {
        value
            .get(*key)
            .and_then(Value::as_i64)
            .map(|number| number as i32)
    })
}

#[cfg(test)]
mod tests {
    use gaeactor_entity::EntityRecord;
    use serde_json::json;

    use super::*;
    use crate::{
        spatial::{SpatialEvent, SpatialObservation},
        state::SimulationState,
    };

    #[test]
    fn ooda_reflection_effects_follow_sensor_add_and_remove() {
        let mut state = SimulationState::default();
        state.runtime_entity_catalog.replace_all(vec![
            EntityRecord {
                entity_id: "runtime-owner".to_string(),
                entity_kind: "generic-owner".to_string(),
                payload: json!({
                    "fldmds": [{
                        "smds": [{
                            "fldid": "sensor-alpha"
                        }]
                    }]
                }),
            },
            EntityRecord {
                entity_id: "runtime-observed".to_string(),
                entity_kind: "generic-observed".to_string(),
                payload: json!({}),
            },
        ]);
        state.runtime_ooda_catalog.insert(
            "runtime-owner".to_string(),
            vec![OodaScriptTemplate {
                script_id: Some("ooda-reflection".to_string()),
                script_name: Some("reflection".to_string()),
                usage_filter: Some(8),
                effect_kind: OodaEffectKind::ReflectionSensingMedia,
            }],
        );

        let add_events = ooda_effect_events_for_spatial_event(
            &mut state,
            &SpatialEvent {
                event_type: "sensor.add".to_string(),
                entity_id: "runtime-observed".to_string(),
                sensor_id: "sensor-alpha".to_string(),
                observation: Some(SpatialObservation {
                    entity_lng: 1.0,
                    entity_lat: 2.0,
                    sensor_lng: 3.0,
                    sensor_lat: 4.0,
                    range_km: 1.0,
                    bearing_deg: 90.0,
                    signal: None,
                }),
                previous_observation: None,
            },
            1,
            json!({ "lon": 1.0, "lat": 2.0 }),
            json!({ "lon": 3.0, "lat": 4.0 }),
        );
        let add_types = add_events
            .iter()
            .map(|(event_type, _)| event_type.as_str())
            .collect::<Vec<_>>();
        assert!(add_types.contains(&"ooda.triggered"));
        assert!(add_types.contains(&"ooda.effect_applied"));
        assert!(add_types.contains(&"smd.reflection.created"));
        assert!(add_types.contains(&"smd.reflection.oriented"));
        assert_eq!(state.smd_effects.len(), 1);

        let update_events = ooda_effect_events_for_spatial_event(
            &mut state,
            &SpatialEvent {
                event_type: "sensor.update".to_string(),
                entity_id: "runtime-observed".to_string(),
                sensor_id: "sensor-alpha".to_string(),
                observation: Some(SpatialObservation {
                    entity_lng: 1.1,
                    entity_lat: 2.1,
                    sensor_lng: 3.0,
                    sensor_lat: 4.0,
                    range_km: 1.1,
                    bearing_deg: 91.0,
                    signal: None,
                }),
                previous_observation: Some(SpatialObservation {
                    entity_lng: 1.0,
                    entity_lat: 2.0,
                    sensor_lng: 3.0,
                    sensor_lat: 4.0,
                    range_km: 1.0,
                    bearing_deg: 90.0,
                    signal: None,
                }),
            },
            2,
            json!({ "lon": 1.1, "lat": 2.1 }),
            json!({ "lon": 3.0, "lat": 4.0 }),
        );
        let update_types = update_events
            .iter()
            .map(|(event_type, _)| event_type.as_str())
            .collect::<Vec<_>>();
        assert!(update_types.contains(&"ooda.triggered"));
        assert!(update_types.contains(&"ooda.effect_applied"));
        assert!(update_types.contains(&"smd.reflection.oriented"));
        assert_eq!(state.smd_effects.len(), 1);

        let remove_events = ooda_effect_events_for_spatial_event(
            &mut state,
            &SpatialEvent {
                event_type: "sensor.remove".to_string(),
                entity_id: "runtime-observed".to_string(),
                sensor_id: "sensor-alpha".to_string(),
                observation: None,
                previous_observation: Some(SpatialObservation {
                    entity_lng: 1.1,
                    entity_lat: 2.1,
                    sensor_lng: 3.0,
                    sensor_lat: 4.0,
                    range_km: 1.1,
                    bearing_deg: 91.0,
                    signal: None,
                }),
            },
            3,
            json!({ "lon": 1.0, "lat": 2.0 }),
            json!({ "lon": 3.0, "lat": 4.0 }),
        );
        let remove_types = remove_events
            .iter()
            .map(|(event_type, _)| event_type.as_str())
            .collect::<Vec<_>>();
        assert!(remove_types.contains(&"ooda.triggered"));
        assert!(remove_types.contains(&"ooda.effect_applied"));
        assert!(remove_types.contains(&"smd.reflection.recycled"));
        assert!(state.smd_effects.is_empty());
    }
}
