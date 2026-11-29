use gaeactor_core::{
    AgentSensingCoordinateSnapshot, AgentSensingMediaInfoSnapshot, AgentTransSnapshot,
    ControlStateSnapshot, EvaluationPlanCommand, EvaluationResult, EventWindow, ExperimentCommand,
    FormationSnapshot, HandleAgentAssignment, HandleAgentAssignmentResult, LogDirInfo, PoiCommand,
    PoiCommandParameter, PoiCommandResult, ReplayFrameRecord, ReplayWindow, ReviewControlCommand,
    ReviewLoadCommand, ReviewParamSnapshot, ReviewRangeSnapshot, ReviewSummary,
    RuntimePatternCommand, RuntimeSnapshot, ScriptUpdateCommand, SimulationEventRecord,
    SimulationRangeSnapshot,
};
use gaeactor_dynamics::EntityKinematics;
use gaeactor_entity::EntityRecord;
use gaeactor_event::EventFilter;
use gaeactor_model_sdk::{PluginExecutionContext, PluginKind, binding_storage_key};
use gaeactor_replay::{DeltaFrame, ReviewSession};
use gaeactor_transmit::TransmissionChannel;
use serde_json::{Value, json};
use std::{collections::BTreeMap, f64::consts::TAU};

use crate::{
    script_compat::typed_action_events,
    snapshot::build_runtime_snapshot,
    spatial::SpatialIndexSnapshot,
    state::{SharedSimulationRuntime, SimulationState},
    support::{
        format_elapsed_millis, format_speed, normalize_history_limit, normalize_positive_speed,
        plugin_kind_label, unix_timestamp_millis,
    },
};

#[derive(Debug, Clone, Default, PartialEq)]
pub struct AgentDtSnapshot {
    pub agent_id: String,
    pub type_name: String,
    pub dt: f64,
    pub ncycles: i32,
    pub status: String,
}

#[derive(Debug, Clone, Default, PartialEq)]
pub struct FormationAgentsChangeSnapshot {
    pub formationstr: String,
    pub formationcode: String,
    pub agentid: String,
    pub operate: String,
    pub benableautocreatefromation: bool,
    pub status: i32,
}

impl SharedSimulationRuntime {
    pub fn apply_poi_command(&self, command: PoiCommand) -> PoiCommandResult {
        let mut state = self.inner.write().expect("simulation state poisoned");
        let simid = state
            .active_sim_id
            .clone()
            .or_else(|| command.record_sig.clone())
            .or_else(|| command.pattern_id.clone());

        if command
            .poiname
            .as_deref()
            .is_some_and(|value| !value.is_empty())
            && command
                .poicmd
                .as_deref()
                .is_some_and(|value| !value.is_empty())
        {
            let target_id = command.poiname.clone();
            Self::publish_message(
                &mut state,
                TransmissionChannel::RuntimeControl,
                simid.clone(),
                json!({
                    "target": "poi",
                    "poiname": command.poiname,
                    "poicmd": command.poicmd,
                    "patternId": command.pattern_id,
                }),
            );
            Self::push_event(
                &mut state,
                "poi_command_applied",
                simid,
                json!({
                    "target": "poi",
                    "poiname": target_id,
                    "poicmd": command.poicmd,
                    "patternId": command.pattern_id,
                }),
            );
            Self::publish_runtime_state(&mut state);
            return PoiCommandResult {
                processed: true,
                target: "poi".to_string(),
                target_id,
                actions_applied: 0,
                diagnostics: vec!["poi command accepted".to_string()],
            };
        }

        let Some(agent_id) = command.agent_id.clone().filter(|value| !value.is_empty()) else {
            return PoiCommandResult {
                processed: false,
                target: "unknown".to_string(),
                target_id: None,
                actions_applied: 0,
                diagnostics: vec!["poi command did not include agentId or poiname".to_string()],
            };
        };

        let Some(bindings) = state.runtime_plugin_catalog.get(&agent_id).cloned() else {
            return PoiCommandResult {
                processed: false,
                target: "agent".to_string(),
                target_id: Some(agent_id),
                actions_applied: 0,
                diagnostics: vec!["runtime agent does not have plugin bindings".to_string()],
            };
        };

        let Some(action_catalog) = state.runtime_action_catalog.get(&agent_id).cloned() else {
            return PoiCommandResult {
                processed: false,
                target: "agent".to_string(),
                target_id: Some(agent_id),
                actions_applied: 0,
                diagnostics: vec!["runtime agent does not expose action templates".to_string()],
            };
        };

        let mut runtime_states = state
            .runtime_plugin_states
            .get(&agent_id)
            .cloned()
            .unwrap_or_default();
        let mut actions_applied = 0usize;
        let mut diagnostics = Vec::new();
        let mut action_keywords = Vec::new();
        let context = PluginExecutionContext {
            sim_id: simid.clone(),
            entity_id: agent_id.clone(),
            entity_kind: bindings.entity_kind.clone(),
            delta_seconds: 0.0,
            timestamp_ms: unix_timestamp_millis(),
        };

        for parameter in command.parameters {
            let action_keyword = parameter.axn_keyword.clone();
            Self::push_event(
                &mut state,
                "action.invoked",
                simid.clone(),
                json!({
                    "source": "poi",
                    "agentId": agent_id,
                    "actionKeyword": action_keyword,
                    "axnVars": parameter.axn_vars.clone(),
                }),
            );
            let Some(action_template) = action_catalog.get(&parameter.axn_keyword).cloned() else {
                diagnostics.push(format!(
                    "unknown action keyword `{}`",
                    parameter.axn_keyword
                ));
                continue;
            };

            let plugin_command =
                Self::build_plugin_command(&bindings, &action_template, &parameter);
            let binding_indexes =
                Self::select_binding_indexes_for_action(&bindings, &action_template);
            if action_template.action_keyword == "Launch" {
                anchor_launch_route_to_release_point(&mut state, &agent_id, &plugin_command.params);
                seed_release_kinematics(
                    &state,
                    &bindings,
                    &binding_indexes,
                    &agent_id,
                    &mut runtime_states,
                );
            }
            let action_metadata = json!({
                "params": plugin_command.params.clone(),
            });
            for (event_type, payload) in
                typed_action_events(&action_keyword, &agent_id, "poi", &action_metadata)
            {
                Self::push_event(&mut state, &event_type, simid.clone(), payload);
            }

            match state.dynamics_host.execute_binding_indexes(
                &bindings,
                &binding_indexes,
                &runtime_states,
                &context,
                Some(&plugin_command),
            ) {
                Ok(results) => {
                    if results.is_empty() {
                        diagnostics.push(format!(
                            "action `{}` did not match any runtime bindings",
                            action_template.action_keyword
                        ));
                        continue;
                    }

                    for result in results {
                        runtime_states.insert(result.binding_key.clone(), result.state.clone());
                        apply_action_result_kinematics(
                            &mut state,
                            &agent_id,
                            &result.state,
                            context.timestamp_ms,
                        );
                        for emitted_event in result.emitted_events {
                            Self::push_event(
                                &mut state,
                                "plugin_action_emitted",
                                simid.clone(),
                                json!({
                                    "agentId": agent_id,
                                    "bindingKey": result.binding_key,
                                    "pluginName": result.plugin_name,
                                    "pluginKind": plugin_kind_label(result.plugin_kind),
                                    "event": emitted_event,
                                }),
                            );
                        }
                        diagnostics.extend(result.diagnostics);
                    }

                    actions_applied += 1;
                    action_keywords.push(action_template.action_keyword.clone());
                    if action_template.action_keyword == "Launch" {
                        mark_runtime_entity_released(&mut state, &agent_id);
                    }
                    Self::push_event(
                        &mut state,
                        "action.applied",
                        simid.clone(),
                        json!({
                            "source": "poi",
                            "agentId": agent_id,
                            "actionKeyword": action_template.action_keyword,
                            "runtimePluginStateCount": runtime_states.len(),
                        }),
                    );
                }
                Err(error) => diagnostics.push(error.to_string()),
            }
        }

        state
            .runtime_plugin_states
            .insert(agent_id.clone(), runtime_states.clone());
        Self::publish_message(
            &mut state,
            TransmissionChannel::RuntimeControl,
            simid.clone(),
            json!({
                "target": "agent",
                "agentId": agent_id,
                "actionsApplied": actions_applied,
                "actionKeywords": action_keywords,
                "diagnostics": diagnostics,
            }),
        );
        Self::push_event(
            &mut state,
            "poi_command_applied",
            simid,
            json!({
                "target": "agent",
                "agentId": agent_id,
                "actionsApplied": actions_applied,
                "actionKeywords": action_keywords,
                "diagnostics": diagnostics,
                "runtimePluginStateCount": runtime_states.len(),
            }),
        );
        Self::publish_runtime_state(&mut state);

        PoiCommandResult {
            processed: actions_applied > 0,
            target: "agent".to_string(),
            target_id: Some(agent_id),
            actions_applied,
            diagnostics,
        }
    }

    pub(crate) fn apply_action_parameter_locked(
        state: &mut SimulationState,
        simid: Option<String>,
        source: &str,
        agent_id: &str,
        parameter: PoiCommandParameter,
        metadata: Value,
    ) -> (bool, Vec<String>) {
        let mut diagnostics = Vec::new();
        let action_keyword = parameter.axn_keyword.clone();
        Self::push_event(
            state,
            "action.invoked",
            simid.clone(),
            json!({
                "source": source,
                "agentId": agent_id,
                "actionKeyword": action_keyword,
                "axnVars": parameter.axn_vars.clone(),
                "metadata": metadata,
            }),
        );
        let Some(bindings) = state.runtime_plugin_catalog.get(agent_id).cloned() else {
            if action_keyword == "Launch" {
                for (event_type, payload) in
                    typed_action_events(&action_keyword, agent_id, source, &metadata)
                {
                    Self::push_event(state, &event_type, simid.clone(), payload);
                }
            }
            diagnostics.push("runtime agent does not have plugin bindings".to_string());
            Self::push_event(
                state,
                "script.unsupported",
                simid,
                json!({
                    "source": source,
                    "agentId": agent_id,
                    "keyword": action_keyword,
                    "scriptType": "action",
                    "reason": "missing_runtime_plugin_bindings",
                    "metadata": metadata,
                }),
            );
            return (false, diagnostics);
        };

        let Some(action_catalog) = state.runtime_action_catalog.get(agent_id).cloned() else {
            if action_keyword == "Launch" {
                for (event_type, payload) in
                    typed_action_events(&action_keyword, agent_id, source, &metadata)
                {
                    Self::push_event(state, &event_type, simid.clone(), payload);
                }
            }
            diagnostics.push("runtime agent does not expose action templates".to_string());
            Self::push_event(
                state,
                "script.unsupported",
                simid,
                json!({
                    "source": source,
                    "agentId": agent_id,
                    "keyword": action_keyword,
                    "scriptType": "action",
                    "reason": "missing_action_template_catalog",
                    "metadata": metadata,
                }),
            );
            return (false, diagnostics);
        };

        let Some(action_template) = action_catalog.get(&parameter.axn_keyword).cloned() else {
            if action_keyword == "Launch" {
                for (event_type, payload) in
                    typed_action_events(&action_keyword, agent_id, source, &metadata)
                {
                    Self::push_event(state, &event_type, simid.clone(), payload);
                }
            }
            diagnostics.push(format!(
                "unknown action keyword `{}`",
                parameter.axn_keyword
            ));
            Self::push_event(
                state,
                "script.unsupported",
                simid,
                json!({
                    "source": source,
                    "agentId": agent_id,
                    "keyword": action_keyword,
                    "scriptType": "action",
                    "reason": "unknown_action_keyword",
                    "metadata": metadata,
                }),
            );
            return (false, diagnostics);
        };

        let mut runtime_states = state
            .runtime_plugin_states
            .get(agent_id)
            .cloned()
            .unwrap_or_default();
        let context = PluginExecutionContext {
            sim_id: simid.clone(),
            entity_id: agent_id.to_string(),
            entity_kind: bindings.entity_kind.clone(),
            delta_seconds: 0.0,
            timestamp_ms: unix_timestamp_millis(),
        };
        let plugin_command = Self::build_plugin_command(&bindings, &action_template, &parameter);
        let binding_indexes = Self::select_binding_indexes_for_action(&bindings, &action_template);
        if action_template.action_keyword == "Launch" {
            anchor_launch_route_to_release_point(state, agent_id, &plugin_command.params);
            seed_release_kinematics(
                state,
                &bindings,
                &binding_indexes,
                agent_id,
                &mut runtime_states,
            );
        }
        let action_metadata = merge_action_metadata(&metadata, &plugin_command.params);
        for (event_type, payload) in
            typed_action_events(&action_keyword, agent_id, source, &action_metadata)
        {
            Self::push_event(state, &event_type, simid.clone(), payload);
        }

        match state.dynamics_host.execute_binding_indexes(
            &bindings,
            &binding_indexes,
            &runtime_states,
            &context,
            Some(&plugin_command),
        ) {
            Ok(results) => {
                if results.is_empty() {
                    diagnostics.push(format!(
                        "action `{}` did not match any runtime bindings",
                        action_template.action_keyword
                    ));
                    return (false, diagnostics);
                }

                for result in results {
                    runtime_states.insert(result.binding_key.clone(), result.state.clone());
                    apply_action_result_kinematics(
                        state,
                        agent_id,
                        &result.state,
                        context.timestamp_ms,
                    );
                    for emitted_event in result.emitted_events {
                        Self::push_event(
                            state,
                            "plugin_action_emitted",
                            simid.clone(),
                            json!({
                                "agentId": agent_id,
                                "bindingKey": result.binding_key,
                                "pluginName": result.plugin_name,
                                "pluginKind": plugin_kind_label(result.plugin_kind),
                                "event": emitted_event,
                                "source": source,
                            }),
                        );
                    }
                    diagnostics.extend(result.diagnostics);
                }

                state
                    .runtime_plugin_states
                    .insert(agent_id.to_string(), runtime_states.clone());
                if action_template.action_keyword == "Launch" {
                    mark_runtime_entity_released(state, agent_id);
                }
                Self::push_event(
                    state,
                    "action.applied",
                    simid,
                    json!({
                        "source": source,
                        "agentId": agent_id,
                        "actionKeyword": action_template.action_keyword,
                        "runtimePluginStateCount": runtime_states.len(),
                        "metadata": metadata,
                    }),
                );
                (true, diagnostics)
            }
            Err(error) => {
                diagnostics.push(error.to_string());
                (false, diagnostics)
            }
        }
    }

    pub fn load_review(&self, command: ReviewLoadCommand) {
        let mut state = self.inner.write().expect("simulation state poisoned");
        Self::stop_tick_loop_locked(&mut state);
        state.status = gaeactor_core::EngineStatus::Reviewing;
        state.last_review = Some(command.clone());

        let simid = state.active_sim_id.clone();
        state
            .review_session
            .mark_loaded(simid.clone(), command.reviewdata.len());
        Self::publish_message(
            &mut state,
            TransmissionChannel::ReviewStream,
            simid.clone(),
            json!({
                "operate": command.operate,
                "reviewdataSize": command.reviewdata.len(),
            }),
        );
        Self::push_event(
            &mut state,
            "review_loaded",
            simid,
            json!({ "reviewdataSize": command.reviewdata.len() }),
        );
        Self::publish_runtime_state(&mut state);
    }

    pub fn control_review(&self, command: ReviewControlCommand) -> ControlStateSnapshot {
        let mut state = self.inner.write().expect("simulation state poisoned");
        state.status = gaeactor_core::EngineStatus::Reviewing;
        state.last_review_control = Some(command.clone());
        let mut response = ControlStateSnapshot {
            ctrltype: command.ctrltype.clone(),
            ctrlparam: command.ctrlparam.clone(),
            ctrlparam_status: None,
        };

        if command.ctrltype == "prgctrl" {
            match normalize_positive_speed(&command.ctrlparam) {
                Some(speed) => {
                    state.review_speed = speed;
                    response.ctrlparam_status = Some("ok".to_string());
                }
                None => {
                    response.ctrlparam_status = Some("failed invalid speed".to_string());
                }
            }
        }

        let simid = state.active_sim_id.clone();
        state.review_session.apply_control(
            command.simid.clone().or_else(|| simid.clone()),
            command.record_sig.clone(),
            command.ctrltype.clone(),
            command.ctrlparam.clone(),
        );
        let review_speed = state.review_speed;
        Self::publish_message(
            &mut state,
            TransmissionChannel::ReviewStream,
            simid.clone(),
            json!({
                "ctrltype": command.ctrltype,
                "ctrlparam": command.ctrlparam,
                "recordSig": command.record_sig,
                "reviewSpeed": review_speed,
            }),
        );
        Self::push_event(
            &mut state,
            "review_control_applied",
            simid,
            json!({
                "ctrltype": command.ctrltype,
                "ctrlparam": command.ctrlparam,
                "reviewSpeed": review_speed,
            }),
        );
        Self::publish_runtime_state(&mut state);
        response
    }

    pub fn submit_evaluation_plan(&self, command: EvaluationPlanCommand) {
        let mut state = self.inner.write().expect("simulation state poisoned");
        state.evaluation_result = EvaluationResult {
            consensus_params: vec![command.payload.clone()],
            timestamp: "1970-01-01T00:00:00Z".to_string(),
        };
        let consensus_params_count = state.evaluation_result.consensus_params.len();
        let evaluation_timestamp = state.evaluation_result.timestamp.clone();

        let simid = state.active_sim_id.clone();
        Self::publish_message(
            &mut state,
            TransmissionChannel::EvaluationResult,
            simid.clone(),
            json!({
                "consensusParamsCount": consensus_params_count,
                "timestamp": evaluation_timestamp,
            }),
        );
        Self::push_event(
            &mut state,
            "evaluation_plan_submitted",
            simid,
            json!({
                "consensusParamsCount": consensus_params_count,
            }),
        );
        Self::publish_runtime_state(&mut state);
    }

    pub fn evaluation_result(&self) -> EvaluationResult {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .evaluation_result
            .clone()
    }

    pub fn runtime_entities(&self) -> Vec<EntityRecord> {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .runtime_entity_catalog
            .entities
            .clone()
    }

    pub fn known_entities(&self) -> Vec<EntityRecord> {
        let state = self.inner.read().expect("simulation state poisoned");
        let mut entities = BTreeMap::new();

        for entity in &state.entity_catalog.entities {
            entities.insert(entity.entity_id.clone(), entity.clone());
        }
        for entity in &state.runtime_entity_catalog.entities {
            entities.insert(entity.entity_id.clone(), entity.clone());
        }

        entities.into_values().collect()
    }

    pub fn design_entities(&self) -> Vec<EntityRecord> {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .entity_catalog
            .entities
            .clone()
    }

    pub fn runtime_pattern_commands(&self) -> Vec<RuntimePatternCommand> {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .runtime_pattern_catalog
            .values()
            .cloned()
            .collect()
    }

    pub fn active_experiment(&self) -> Option<ExperimentCommand> {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .last_experiment
            .clone()
    }

    pub fn latest_experiment_config(&self) -> Option<Value> {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .last_experiment_config
            .clone()
    }

    pub fn latest_experiment_data(&self) -> Option<Value> {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .experiment_data
            .clone()
    }

    pub fn handle_agent_assignments(&self) -> Vec<HandleAgentAssignment> {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .handle_agent_assignments
            .values()
            .cloned()
            .collect()
    }

    pub fn apply_agent_operate(&self, agent_id: String, operate: String) -> bool {
        let mut state = self.inner.write().expect("simulation state poisoned");
        let exists = find_known_entity(&state, &agent_id).is_some();

        if exists {
            let simid = state.active_sim_id.clone();
            Self::publish_message(
                &mut state,
                TransmissionChannel::RuntimeControl,
                simid.clone(),
                json!({
                    "agentId": agent_id,
                    "operate": operate,
                }),
            );
            Self::push_event(
                &mut state,
                "agent_operate_applied",
                simid,
                json!({
                    "agentId": agent_id,
                    "operate": operate,
                }),
            );
            Self::publish_runtime_state(&mut state);
        }

        exists
    }

    pub fn formations(&self) -> Vec<FormationSnapshot> {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .formation_catalog
            .values()
            .cloned()
            .collect()
    }

    pub fn apply_formations_agents_changes(
        &self,
        changes: Vec<FormationAgentsChangeSnapshot>,
    ) -> Vec<FormationAgentsChangeSnapshot> {
        let mut state = self.inner.write().expect("simulation state poisoned");
        let simid = state.active_sim_id.clone();
        let mut results = Vec::with_capacity(changes.len());

        for change in changes {
            let mut result = change.clone();
            result.status = -111;

            match change.operate.as_str() {
                "moveto_sig" => {
                    let status = move_agent_to_formation_by_sig(
                        &mut state,
                        &change.agentid,
                        &change.formationstr,
                        &change.formationcode,
                        change.benableautocreatefromation,
                    );
                    result.status = if status { 1 } else { 0 };
                }
                "removefrom_sig" => {
                    let removed = remove_agent_from_formation_by_sig(
                        &mut state,
                        &change.agentid,
                        &change.formationstr,
                    );
                    result.status = if removed { 1 } else { 0 };
                }
                "moveto_code" => {
                    let status = resolve_formation_sig_by_code(&state, &change.formationstr)
                        .map(|formation_sig| {
                            move_agent_to_formation_by_sig(
                                &mut state,
                                &change.agentid,
                                &formation_sig,
                                &change.formationstr,
                                false,
                            )
                        })
                        .unwrap_or(false);
                    result.status = if status { 1 } else { 0 };
                }
                "removefrom_code" => {
                    let removed = resolve_formation_sig_by_code(&state, &change.formationstr)
                        .map(|formation_sig| {
                            remove_agent_from_formation_by_sig(
                                &mut state,
                                &change.agentid,
                                &formation_sig,
                            )
                        })
                        .unwrap_or(false);
                    result.status = if removed { 1 } else { 0 };
                }
                "append_formation" => {
                    append_formation(&mut state, &change.formationstr, &change.formationcode);
                    result.status = 1;
                }
                "remove_formation_by_sig" => {
                    let removed = state
                        .formation_catalog
                        .remove(&change.formationstr)
                        .is_some();
                    result.status = if removed { 1 } else { 0 };
                }
                "remove_formation_by_code" => {
                    let removed = resolve_formation_sig_by_code(&state, &change.formationstr)
                        .map(|formation_sig| {
                            state.formation_catalog.remove(&formation_sig).is_some()
                        })
                        .unwrap_or(false);
                    result.status = if removed { 1 } else { 0 };
                }
                _ => {
                    result.status = 0;
                }
            }

            results.push(result);
        }

        if !results.is_empty() {
            state.formation_count = state.formation_catalog.len();
            let formation_count = state.formation_count;
            Self::publish_message(
                &mut state,
                TransmissionChannel::RuntimeControl,
                simid.clone(),
                json!({
                    "formationagents": results
                        .iter()
                        .map(|item| json!({
                            "formationstr": item.formationstr,
                            "formationcode": item.formationcode,
                            "agentid": item.agentid,
                            "operate": item.operate,
                            "benableautocreatefromation": item.benableautocreatefromation,
                            "status": item.status,
                        }))
                        .collect::<Vec<_>>(),
                }),
            );
            Self::push_event(
                &mut state,
                "formations_agents_updated",
                simid,
                json!({
                    "formationCount": formation_count,
                    "changeCount": results.len(),
                }),
            );
            Self::publish_runtime_state(&mut state);
        }

        results
    }

    pub fn runtime_speed_value(&self) -> f64 {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .runtime_speed
    }

    pub fn total_event_count(&self) -> usize {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .event_log
            .events
            .len()
    }

    pub fn script_version_code(&self) -> i32 {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .script_version_code
    }

    pub fn set_script_version_code(&self, version_code: i32) -> i32 {
        let mut state = self.inner.write().expect("simulation state poisoned");
        state.script_version_code = version_code.max(1);
        let script_version_code = state.script_version_code;
        let simid = state.active_sim_id.clone();

        Self::publish_message(
            &mut state,
            TransmissionChannel::RuntimeControl,
            simid.clone(),
            json!({
                "scriptVersionCode": script_version_code,
            }),
        );
        Self::push_event(
            &mut state,
            "script_version_updated",
            simid,
            json!({
                "scriptVersionCode": script_version_code,
            }),
        );
        Self::publish_runtime_state(&mut state);
        script_version_code
    }

    pub fn update_script_content(&self, command: ScriptUpdateCommand) -> BTreeMap<String, String> {
        let mut state = self.inner.write().expect("simulation state poisoned");
        let agent_id = command.agent_id.trim().to_string();
        let script_type = command.script_type.trim().to_string();

        if agent_id.is_empty() || script_type.is_empty() {
            return BTreeMap::new();
        }

        let scripts = state.script_store.entry(agent_id.clone()).or_default();
        scripts.insert(script_type.clone(), command.content);
        let snapshot = scripts.clone();
        let script_count = snapshot.len();
        let simid = state.active_sim_id.clone();
        let message_agent_id = agent_id.clone();
        let message_script_type = script_type.clone();
        let event_agent_id = agent_id.clone();
        let event_script_type = script_type.clone();

        Self::publish_message(
            &mut state,
            TransmissionChannel::RuntimeControl,
            simid.clone(),
            json!({
                "agentId": message_agent_id,
                "scriptType": message_script_type,
                "scriptCount": script_count,
            }),
        );
        Self::push_event(
            &mut state,
            "script_content_updated",
            simid,
            json!({
                "agentId": event_agent_id,
                "scriptType": event_script_type,
                "scriptCount": script_count,
            }),
        );
        Self::publish_runtime_state(&mut state);
        snapshot
    }

    pub fn script_contents_for_agent(&self, agent_id: &str) -> BTreeMap<String, String> {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .script_store
            .get(agent_id)
            .cloned()
            .unwrap_or_default()
    }

    pub fn set_script_debug_mode(
        &self,
        enabled: bool,
        agent_id: Option<String>,
    ) -> (bool, Option<String>) {
        let mut state = self.inner.write().expect("simulation state poisoned");
        let normalized_agent_id = agent_id.and_then(|value| {
            let trimmed = value.trim();
            if trimmed.is_empty() {
                None
            } else {
                Some(trimmed.to_string())
            }
        });

        state.script_debug_enabled = enabled;
        state.script_debug_agent_id = if enabled {
            normalized_agent_id.clone()
        } else {
            None
        };
        let simid = state.active_sim_id.clone();
        let debug_agent_id = state.script_debug_agent_id.clone();
        let event_agent_id = debug_agent_id.clone();

        Self::publish_message(
            &mut state,
            TransmissionChannel::RuntimeControl,
            simid.clone(),
            json!({
                "scriptDebugEnabled": enabled,
                "scriptDebugAgentId": debug_agent_id,
            }),
        );
        Self::push_event(
            &mut state,
            "script_debug_mode_updated",
            simid,
            json!({
                "enabled": enabled,
                "agentId": event_agent_id,
            }),
        );
        Self::publish_runtime_state(&mut state);
        (
            state.script_debug_enabled,
            state.script_debug_agent_id.clone(),
        )
    }

    pub fn agents_dt(&self) -> Vec<AgentDtSnapshot> {
        let state = self.inner.read().expect("simulation state poisoned");
        let mut snapshots = BTreeMap::new();

        for pattern in state.runtime_pattern_catalog.values() {
            for agent in &pattern.pattern_agents {
                let fallback_dt =
                    extract_f64(&agent.payload, &["dt", "running_dt", "stepDt"]).unwrap_or(1.0);
                let fallback_ncycles = agent
                    .ncycles
                    .or_else(|| extract_i32(&agent.payload, &["ncycles", "NCycles"]))
                    .unwrap_or(1);
                let control = state.agent_dt_controls.get(&agent.agent_id);

                snapshots.insert(
                    agent.agent_id.clone(),
                    AgentDtSnapshot {
                        agent_id: agent.agent_id.clone(),
                        type_name: String::new(),
                        dt: control.map(|item| item.dt).unwrap_or(fallback_dt),
                        ncycles: control.map(|item| item.ncycles).unwrap_or(fallback_ncycles),
                        status: String::new(),
                    },
                );
            }
        }

        snapshots.into_values().collect()
    }

    pub fn set_agents_dt(&self, updates: Vec<AgentDtSnapshot>) -> Vec<AgentDtSnapshot> {
        let mut state = self.inner.write().expect("simulation state poisoned");
        let mut results = Vec::with_capacity(updates.len());

        for update in updates {
            let fallback = state
                .runtime_pattern_catalog
                .values()
                .flat_map(|pattern| pattern.pattern_agents.iter())
                .find(|agent| agent.agent_id == update.agent_id)
                .map(|agent| {
                    (
                        extract_f64(&agent.payload, &["dt", "running_dt", "stepDt"]).unwrap_or(1.0),
                        agent.ncycles.unwrap_or(1),
                    )
                })
                .unwrap_or((update.dt.max(0.0), update.ncycles.max(0)));
            let exists = find_known_entity(&state, &update.agent_id).is_some()
                || state
                    .runtime_pattern_catalog
                    .values()
                    .flat_map(|pattern| pattern.pattern_agents.iter())
                    .any(|agent| agent.agent_id == update.agent_id);

            let result = if exists {
                let control = state
                    .agent_dt_controls
                    .entry(update.agent_id.clone())
                    .or_insert_with(|| crate::state::AgentDtControlState {
                        dt: fallback.0,
                        ncycles: fallback.1,
                    });

                match update.type_name.as_str() {
                    "set_dt" => {
                        control.dt = update.dt.max(0.0);
                    }
                    "set_ncycles" => {
                        control.ncycles = update.ncycles.max(0);
                    }
                    _ => {
                        control.dt = update.dt.max(0.0);
                        control.ncycles = update.ncycles.max(0);
                    }
                }

                AgentDtSnapshot {
                    agent_id: update.agent_id,
                    type_name: update.type_name,
                    dt: control.dt,
                    ncycles: control.ncycles,
                    status: "successed".to_string(),
                }
            } else {
                AgentDtSnapshot {
                    agent_id: update.agent_id,
                    type_name: update.type_name,
                    dt: update.dt,
                    ncycles: update.ncycles,
                    status: "failed agent unknown".to_string(),
                }
            };

            results.push(result);
        }

        if !results.is_empty() {
            let simid = state.active_sim_id.clone();
            Self::publish_message(
                &mut state,
                TransmissionChannel::RuntimeControl,
                simid.clone(),
                json!({
                    "agentsdt": results
                        .iter()
                        .map(|item| json!({
                            "agentId": item.agent_id,
                            "type": item.type_name,
                            "dt": item.dt,
                            "ncycles": item.ncycles,
                            "status": item.status,
                        }))
                        .collect::<Vec<_>>(),
                }),
            );
            Self::push_event(
                &mut state,
                "agents_dt_updated",
                simid,
                json!({
                    "count": results.len(),
                }),
            );
            Self::publish_runtime_state(&mut state);
        }

        results
    }

    pub fn apply_handle_agent_assignments(
        &self,
        assignments: Vec<HandleAgentAssignment>,
    ) -> Vec<HandleAgentAssignmentResult> {
        let mut state = self.inner.write().expect("simulation state poisoned");
        let simid = state.active_sim_id.clone();
        let mut results = Vec::with_capacity(assignments.len());

        for assignment in assignments {
            let status = !assignment.handle_id.is_empty() && !assignment.target_id.is_empty();
            if status {
                let key = format!("{}::{}", assignment.target_id, assignment.handle_id);
                state
                    .handle_agent_assignments
                    .insert(key, assignment.clone());
            }

            results.push(HandleAgentAssignmentResult {
                handle_id: assignment.handle_id,
                target_id: assignment.target_id,
                status,
            });
        }

        if !results.is_empty() {
            let assignment_snapshot = state
                .handle_agent_assignments
                .values()
                .cloned()
                .collect::<Vec<_>>();
            Self::publish_message(
                &mut state,
                TransmissionChannel::RuntimeControl,
                simid.clone(),
                json!({
                    "handleagentids": results,
                }),
            );
            Self::push_event(
                &mut state,
                "handle_agents_updated",
                simid,
                json!({
                    "handleagentids": assignment_snapshot,
                }),
            );
            Self::publish_runtime_state(&mut state);
        }

        results
    }

    pub fn apply_agent_trans(
        &self,
        agent_id: String,
        sensingmediamodsig: String,
        transswitch: bool,
        bset: bool,
    ) -> AgentTransSnapshot {
        let mut state = self.inner.write().expect("simulation state poisoned");
        let detected_target_ids =
            collect_detected_target_ids(&state, &agent_id, &sensingmediamodsig);
        let key = trans_state_key(&agent_id, &sensingmediamodsig);

        if bset {
            let control = state.agent_trans_controls.entry(key.clone()).or_default();
            control.transswitch = transswitch;
        }

        let trans_control = state
            .agent_trans_controls
            .get(&key)
            .cloned()
            .unwrap_or_default();
        let curselect_target_id = trans_control.selected_target_id.and_then(|selected| {
            if detected_target_ids
                .iter()
                .any(|candidate| candidate == &selected)
            {
                Some(selected)
            } else {
                None
            }
        });

        let snapshot = AgentTransSnapshot {
            agent_id,
            sensingmediamodsig,
            transswitch: if bset {
                transswitch
            } else {
                trans_control.transswitch
            },
            bset,
            detected_target_ids,
            curselect_target_id,
            statuserror: if trans_state_exists(&state, &key) {
                "succeed".to_string()
            } else {
                "failed unfind".to_string()
            },
        };

        if snapshot.bset {
            let simid = state.active_sim_id.clone();
            Self::publish_message(
                &mut state,
                TransmissionChannel::RuntimeControl,
                simid.clone(),
                json!({
                    "agentId": snapshot.agent_id,
                    "sensingmediamodsig": snapshot.sensingmediamodsig,
                    "transswitch": snapshot.transswitch,
                    "bset": snapshot.bset,
                    "detectedTargetIds": snapshot.detected_target_ids,
                    "curselectTargetId": snapshot.curselect_target_id,
                    "statuserror": snapshot.statuserror,
                }),
            );
            Self::push_event(
                &mut state,
                "agent_trans_updated",
                simid,
                json!({
                    "agentId": snapshot.agent_id,
                    "sensingmediamodsig": snapshot.sensingmediamodsig,
                    "transswitch": snapshot.transswitch,
                }),
            );
            Self::publish_runtime_state(&mut state);
        }

        snapshot
    }

    pub fn apply_agent_trans_target(
        &self,
        agent_id: String,
        sensingmediamodsig: String,
        selecttargetid: String,
    ) -> AgentTransSnapshot {
        let mut state = self.inner.write().expect("simulation state poisoned");
        let detected_target_ids =
            collect_detected_target_ids(&state, &agent_id, &sensingmediamodsig);
        let key = trans_state_key(&agent_id, &sensingmediamodsig);
        let mut statuserror = "agent sensingmedid failed unfind".to_string();
        let mut curselect_target_id = None;

        if !detected_target_ids.is_empty() {
            let control = state.agent_trans_controls.entry(key.clone()).or_default();
            let normalized_target = if selecttargetid == "-1" {
                String::new()
            } else {
                selecttargetid.clone()
            };

            if normalized_target.is_empty() {
                control.selected_target_id = None;
                curselect_target_id = None;
                statuserror = "agent sensingmedid succeed".to_string();
            } else if detected_target_ids
                .iter()
                .any(|candidate| candidate == &normalized_target)
            {
                control.selected_target_id = Some(normalized_target.clone());
                curselect_target_id = Some(normalized_target);
                statuserror = "agent sensingmedid succeed".to_string();
            } else {
                statuserror = "target failed unfind".to_string();
            }
        }

        let snapshot = AgentTransSnapshot {
            agent_id,
            sensingmediamodsig,
            transswitch: state
                .agent_trans_controls
                .get(&key)
                .map(|control| control.transswitch)
                .unwrap_or(false),
            bset: true,
            detected_target_ids,
            curselect_target_id,
            statuserror,
        };

        if snapshot.statuserror == "agent sensingmedid succeed" {
            let simid = state.active_sim_id.clone();
            Self::publish_message(
                &mut state,
                TransmissionChannel::RuntimeControl,
                simid.clone(),
                json!({
                    "agentId": snapshot.agent_id,
                    "sensingmediamodsig": snapshot.sensingmediamodsig,
                    "selecttargetid": snapshot.curselect_target_id,
                    "statuserror": snapshot.statuserror,
                }),
            );
            Self::push_event(
                &mut state,
                "agent_trans_target_selected",
                simid,
                json!({
                    "agentId": snapshot.agent_id,
                    "sensingmediamodsig": snapshot.sensingmediamodsig,
                    "curselectTargetId": snapshot.curselect_target_id,
                }),
            );
            Self::publish_runtime_state(&mut state);
        }

        snapshot
    }

    pub fn agent_sensingmedia_info(
        &self,
        agent_id: String,
        sensingmedia_id: String,
        request_code: i32,
        request_res: i32,
    ) -> AgentSensingMediaInfoSnapshot {
        let state = self.inner.read().expect("simulation state poisoned");
        let runtime_entity = state
            .runtime_entity_catalog
            .entities
            .iter()
            .find(|entity| entity.entity_id == agent_id);
        let design_entity = state
            .entity_catalog
            .entities
            .iter()
            .find(|entity| entity.entity_id == agent_id);
        let sensing_media = runtime_entity
            .and_then(|item| find_sensing_media(&item.payload, &sensingmedia_id))
            .or_else(|| {
                design_entity.and_then(|item| find_sensing_media(&item.payload, &sensingmedia_id))
            });
        let (center_lng, center_lat, center_hgt, center_ref) = entity_position(
            runtime_entity
                .map(|item| &item.payload)
                .or_else(|| design_entity.map(|item| &item.payload)),
        );
        let sensor_pitch = sensing_media
            .and_then(|item| extract_f64(item, &["pitch"]))
            .unwrap_or_default();
        let sensor_azimuth = sensing_media
            .and_then(|item| extract_f64(item, &["azimuth"]))
            .unwrap_or_default();
        let radius = sensing_media
            .and_then(|item| extract_f64(item, &["radius"]))
            .unwrap_or(500.0);
        let res = if request_res == 0xFF {
            9
        } else {
            request_res.max(1)
        };

        AgentSensingMediaInfoSnapshot {
            agent_id,
            sensingmedia_id,
            request_code,
            request_res,
            sensor_center_lng: center_lng,
            sensor_center_lat: center_lat,
            sensor_center_hgt: center_hgt,
            sensor_center_ref: center_ref,
            sensor_pitch,
            sensor_azimuth,
            res,
            coordinate_freqs: build_sensing_coordinates(
                center_lng,
                center_lat,
                center_hgt,
                center_ref,
                radius,
                res.max(1) as usize,
            ),
        }
    }

    pub fn review_list(&self) -> Vec<ReviewSummary> {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .review_list
            .clone()
    }

    pub fn log_dir(&self) -> LogDirInfo {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .log_dir
            .clone()
    }

    pub fn transmission_count(&self) -> usize {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .transmission_bus
            .total_messages()
    }

    pub fn replay_frame_count(&self) -> usize {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .replay_recorder
            .frame_count()
    }

    pub fn replay_frames(&self) -> Vec<DeltaFrame> {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .replay_recorder
            .snapshot()
    }

    pub fn replay_window(&self, limit: usize) -> ReplayWindow {
        let state = self.inner.read().expect("simulation state poisoned");
        let frames = state.replay_recorder.snapshot();
        let limit = normalize_history_limit(limit);
        let start = frames.len().saturating_sub(limit);

        ReplayWindow {
            total_frames: frames.len(),
            frames: frames[start..]
                .iter()
                .map(|frame| ReplayFrameRecord {
                    frame_index: frame.frame_index,
                    channel: frame.channel.label().to_string(),
                    simid: frame.simid.clone(),
                    payload: frame.payload.clone(),
                })
                .collect(),
            review_session_loaded: state.review_session.loaded,
            loaded_review_bytes: state.review_session.loaded_review_bytes,
            control_count: state.review_session.control_count,
            record_sig: state.review_session.record_sig.clone(),
            last_ctrltype: state.review_session.last_ctrltype.clone(),
            last_ctrlparam: state.review_session.last_ctrlparam.clone(),
            playback_state: state.review_session.playback_state.as_str().to_string(),
            current_frame_index: state.review_session.current_frame_index,
            playback_speed: state.review_session.playback_speed,
        }
    }

    pub fn recent_events(&self, limit: usize) -> EventWindow {
        let state = self.inner.read().expect("simulation state poisoned");
        let limit = normalize_history_limit(limit);

        EventWindow {
            total_events: state.event_log.events.len(),
            events: state
                .event_log
                .recent(limit)
                .iter()
                .map(|event| SimulationEventRecord {
                    event_id: event.event_id.clone(),
                    event_type: event.event_type.clone(),
                    simid: event.simid.clone(),
                    payload: event.payload.clone(),
                    timestamp_ms: event.timestamp_ms,
                })
                .collect(),
        }
    }

    pub fn tracked_events_page(
        &self,
        page: usize,
        page_size: usize,
    ) -> (usize, usize, Vec<SimulationEventRecord>) {
        let state = self.inner.read().expect("simulation state poisoned");
        let page = page.max(1);
        let page_size = normalize_history_limit(page_size).min(100);
        let filter = tracked_event_filter();
        let event_page = state.event_log.page(&filter, page, page_size);

        let events = event_page
            .events
            .iter()
            .map(|event| SimulationEventRecord {
                event_id: event.event_id.clone(),
                event_type: event.event_type.clone(),
                simid: event.simid.clone(),
                payload: event.payload.clone(),
                timestamp_ms: event.timestamp_ms,
            })
            .collect();

        (event_page.total_events, event_page.page, events)
    }

    pub fn review_session(&self) -> ReviewSession {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .review_session
            .clone()
    }

    pub fn runtime_snapshot(&self) -> RuntimeSnapshot {
        let state = self.inner.read().expect("simulation state poisoned");
        build_runtime_snapshot(&state)
    }

    pub fn spatial_index_snapshot(&self) -> SpatialIndexSnapshot {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .spatial_index
            .snapshot()
    }

    pub fn runtime_progress_state(&self) -> ControlStateSnapshot {
        let state = self.inner.read().expect("simulation state poisoned");
        ControlStateSnapshot {
            ctrltype: "prgctrl".to_string(),
            ctrlparam: format_speed(state.runtime_speed),
            ctrlparam_status: None,
        }
    }

    pub fn record_enabled(&self) -> bool {
        self.inner
            .read()
            .expect("simulation state poisoned")
            .record_enabled
    }

    pub fn set_record_enabled(&self, enabled: bool) -> bool {
        let mut state = self.inner.write().expect("simulation state poisoned");
        state.record_enabled = enabled;
        let simid = state.active_sim_id.clone();
        Self::publish_message(
            &mut state,
            TransmissionChannel::RuntimeControl,
            simid.clone(),
            json!({
                "recordCtrl": {
                    "ctrl": enabled,
                }
            }),
        );
        Self::push_event(
            &mut state,
            "record_ctrl_updated",
            simid,
            json!({
                "ctrl": enabled,
            }),
        );
        Self::publish_runtime_state(&mut state);
        enabled
    }

    pub fn runtime_process_state(&self) -> ControlStateSnapshot {
        let state = self.inner.read().expect("simulation state poisoned");
        ControlStateSnapshot {
            ctrltype: "processctrl".to_string(),
            ctrlparam: state
                .last_process_ctrlparam
                .clone()
                .unwrap_or_else(|| match state.status {
                    gaeactor_core::EngineStatus::Running => "start".to_string(),
                    gaeactor_core::EngineStatus::Paused => "pause".to_string(),
                    gaeactor_core::EngineStatus::Stopped => "stop".to_string(),
                    _ => String::new(),
                }),
            ctrlparam_status: None,
        }
    }

    pub fn review_progress_state(&self) -> ControlStateSnapshot {
        let state = self.inner.read().expect("simulation state poisoned");
        ControlStateSnapshot {
            ctrltype: "prgctrl".to_string(),
            ctrlparam: format_speed(state.review_speed),
            ctrlparam_status: None,
        }
    }

    pub fn review_process_state(&self) -> ControlStateSnapshot {
        let state = self.inner.read().expect("simulation state poisoned");
        ControlStateSnapshot {
            ctrltype: "processctrl".to_string(),
            ctrlparam: if !state.review_session.loaded {
                String::new()
            } else if state.review_session.last_ctrltype.as_deref() == Some("processctrl") {
                state
                    .review_session
                    .last_ctrlparam
                    .clone()
                    .unwrap_or_default()
            } else {
                "loaded".to_string()
            },
            ctrlparam_status: None,
        }
    }

    pub fn runtime_param_snapshot(&self) -> ReviewParamSnapshot {
        let state = self.inner.read().expect("simulation state poisoned");
        let step_interval = state.tick_interval_ms.max(1);
        let step_dt = (step_interval as f64 / 1000.0) * state.runtime_speed.max(0.1);
        ReviewParamSnapshot {
            step_interval: step_interval as i32,
            step_dt,
            step_freq: 1000.0 / step_interval as f64,
            one_second_sim_step_second: state.runtime_speed.max(0.1),
            review_speed: 0.0,
            review_status: String::new(),
        }
    }

    pub fn review_param_snapshot(&self) -> ReviewParamSnapshot {
        let state = self.inner.read().expect("simulation state poisoned");
        ReviewParamSnapshot {
            step_interval: 1000,
            step_dt: 1.0,
            step_freq: 1.0,
            one_second_sim_step_second: 1.0,
            review_speed: state.review_speed,
            review_status: if !state.review_session.loaded {
                String::new()
            } else if state.review_session.last_ctrltype.as_deref() == Some("processctrl") {
                state
                    .review_session
                    .last_ctrlparam
                    .clone()
                    .unwrap_or_else(|| "loaded".to_string())
            } else {
                "loaded".to_string()
            },
        }
    }

    pub fn review_range_snapshot(&self) -> ReviewRangeSnapshot {
        let state = self.inner.read().expect("simulation state poisoned");
        let review_events = state
            .event_log
            .events
            .iter()
            .filter(|event| {
                matches!(
                    event.event_type.as_str(),
                    "review_loaded" | "review_control_applied"
                )
            })
            .collect::<Vec<_>>();

        let min_ts = review_events.first().map(|event| event.timestamp_ms);
        let max_ts = review_events.last().map(|event| event.timestamp_ms);
        let elapsed_max = match (min_ts, max_ts) {
            (Some(start), Some(end)) => end.saturating_sub(start),
            _ => 0,
        };

        ReviewRangeSnapshot {
            timestamp_min: min_ts.map(|value| value.to_string()).unwrap_or_default(),
            timestamp_max: max_ts.map(|value| value.to_string()).unwrap_or_default(),
            time_min: if min_ts.is_some() {
                "00 00:00:00.000".to_string()
            } else {
                String::new()
            },
            time_max: if max_ts.is_some() {
                format_elapsed_millis(elapsed_max)
            } else {
                String::new()
            },
            timestamp_review_min: min_ts.map(|value| value.to_string()).unwrap_or_default(),
            time_review_min: if min_ts.is_some() {
                "00 00:00:00.000".to_string()
            } else {
                String::new()
            },
            timestamp_review_max: max_ts.map(|value| value.to_string()).unwrap_or_default(),
            time_review_max: if max_ts.is_some() {
                format_elapsed_millis(elapsed_max)
            } else {
                String::new()
            },
            timestamp_review_cur: max_ts.map(|value| value.to_string()).unwrap_or_default(),
            time_review_cur: if max_ts.is_some() {
                format_elapsed_millis(elapsed_max)
            } else {
                String::new()
            },
            simname: state
                .last_review
                .as_ref()
                .map(|review| review.reviewdata.clone())
                .or_else(|| state.active_sim_id.clone())
                .unwrap_or_default(),
        }
    }

    pub fn simulation_range_snapshot(&self) -> SimulationRangeSnapshot {
        let state = self.inner.read().expect("simulation state poisoned");
        let min_ts = state
            .event_log
            .events
            .first()
            .map(|event| event.timestamp_ms);
        let max_ts = state
            .event_log
            .events
            .last()
            .map(|event| event.timestamp_ms);
        let elapsed_max = match (min_ts, max_ts) {
            (Some(start), Some(end)) => end.saturating_sub(start),
            _ => 0,
        };

        SimulationRangeSnapshot {
            timestamp_min: min_ts.map(|value| value.to_string()).unwrap_or_default(),
            timestamp_max: max_ts.map(|value| value.to_string()).unwrap_or_default(),
            timestamp_cur: max_ts.map(|value| value.to_string()).unwrap_or_default(),
            time_min: if min_ts.is_some() {
                "00 00:00:00.000".to_string()
            } else {
                String::new()
            },
            time_max: if max_ts.is_some() {
                format_elapsed_millis(elapsed_max)
            } else {
                String::new()
            },
            time_cur: if max_ts.is_some() {
                format_elapsed_millis(elapsed_max)
            } else {
                String::new()
            },
            simname: state
                .active_sim_id
                .clone()
                .or_else(|| {
                    state
                        .last_experiment
                        .as_ref()
                        .map(|experiment| experiment.doe_inst_signature.clone())
                })
                .unwrap_or_default(),
        }
    }
}

fn trans_state_key(agent_id: &str, sensingmediamodsig: &str) -> String {
    format!("{agent_id}::{sensingmediamodsig}")
}

fn append_formation(state: &mut SimulationState, formation_sig: &str, formation_code: &str) {
    if formation_sig.is_empty() {
        return;
    }

    state
        .formation_catalog
        .entry(formation_sig.to_string())
        .or_insert_with(|| FormationSnapshot {
            formation_sig: formation_sig.to_string(),
            formation_code: formation_code.to_string(),
            formation_name: formation_code.to_string(),
            formation_name_i18n: String::new(),
            formation_pattern: 0,
            formation_pattern_params: String::new(),
            formation_members: Vec::new(),
        });
}

fn resolve_formation_sig_by_code(state: &SimulationState, formation_code: &str) -> Option<String> {
    state
        .formation_catalog
        .values()
        .find(|formation| formation.formation_code == formation_code)
        .map(|formation| formation.formation_sig.clone())
}

fn remove_agent_from_all_formations(
    state: &mut SimulationState,
    agent_id: &str,
) -> Option<gaeactor_core::FormationMemberSnapshot> {
    let mut removed_member = None;

    for formation in state.formation_catalog.values_mut() {
        if let Some(index) = formation
            .formation_members
            .iter()
            .position(|member| member.agent_id == agent_id)
        {
            let member = formation.formation_members.remove(index);
            removed_member = Some(member);
            normalize_formation_members(&mut formation.formation_members);
        }
    }

    removed_member
}

fn move_agent_to_formation_by_sig(
    state: &mut SimulationState,
    agent_id: &str,
    formation_sig: &str,
    formation_code: &str,
    allow_auto_create: bool,
) -> bool {
    if agent_id.is_empty() || formation_sig.is_empty() {
        return false;
    }

    if !state.formation_catalog.contains_key(formation_sig) {
        if !allow_auto_create {
            return false;
        }
        append_formation(state, formation_sig, formation_code);
    }

    let preserved_member = remove_agent_from_all_formations(state, agent_id).unwrap_or_else(|| {
        gaeactor_core::FormationMemberSnapshot {
            agent_id: agent_id.to_string(),
            ..gaeactor_core::FormationMemberSnapshot::default()
        }
    });

    let Some(formation) = state.formation_catalog.get_mut(formation_sig) else {
        return false;
    };

    if formation
        .formation_members
        .iter()
        .any(|member| member.agent_id == agent_id)
    {
        return true;
    }

    formation.formation_members.push(preserved_member);
    normalize_formation_members(&mut formation.formation_members);

    if formation.formation_code.is_empty() && !formation_code.is_empty() {
        formation.formation_code = formation_code.to_string();
    }

    true
}

fn remove_agent_from_formation_by_sig(
    state: &mut SimulationState,
    agent_id: &str,
    formation_sig: &str,
) -> bool {
    let Some(formation) = state.formation_catalog.get_mut(formation_sig) else {
        return false;
    };

    let Some(index) = formation
        .formation_members
        .iter()
        .position(|member| member.agent_id == agent_id)
    else {
        return false;
    };

    formation.formation_members.remove(index);
    normalize_formation_members(&mut formation.formation_members);
    true
}

fn normalize_formation_members(members: &mut [gaeactor_core::FormationMemberSnapshot]) {
    for (index, member) in members.iter_mut().enumerate() {
        member.member_index = index as i32;
        if member.member_level_path.trim().is_empty() {
            member.member_level_path = format!("/{index}");
        }
        member.is_main_root = index == 0;
    }
}

fn trans_state_exists(state: &SimulationState, key: &str) -> bool {
    state.agent_trans_controls.contains_key(key)
        || !collect_detected_target_ids_by_key(state, key).is_empty()
}

fn collect_detected_target_ids(
    state: &SimulationState,
    agent_id: &str,
    modsig: &str,
) -> Vec<String> {
    collect_detected_target_ids_by_parts(state, agent_id, modsig)
}

fn collect_detected_target_ids_by_key(state: &SimulationState, key: &str) -> Vec<String> {
    let mut parts = key.splitn(2, "::");
    let agent_id = parts.next().unwrap_or_default();
    let modsig = parts.next().unwrap_or_default();
    collect_detected_target_ids_by_parts(state, agent_id, modsig)
}

fn collect_detected_target_ids_by_parts(
    state: &SimulationState,
    agent_id: &str,
    modsig: &str,
) -> Vec<String> {
    let mut target_ids = Vec::new();

    for event in &state.event_log.events {
        let source_agent_id = extract_string(
            &event.payload,
            &["sourceAgentId", "agentId", "agnt_bid", "bid"],
        );
        if source_agent_id.as_deref() != Some(agent_id) {
            continue;
        }

        let event_modsig = extract_string(&event.payload, &["modsig", "sensingMediaModsig"])
            .unwrap_or_else(|| "default".to_string());
        if !modsig.is_empty() && event_modsig != modsig {
            continue;
        }

        if let Some(target_id) = extract_string(
            &event.payload,
            &["targetId", "agnt_aid", "aid", "target_id"],
        ) {
            if !target_ids.iter().any(|candidate| candidate == &target_id) {
                target_ids.push(target_id);
            }
        }
    }

    if !target_ids.is_empty() {
        return target_ids;
    }

    if let Some(entity) = find_known_entity(state, agent_id) {
        if let Some(items) = entity
            .payload
            .get("detectedTargets")
            .or_else(|| entity.payload.get("targets"))
            .and_then(Value::as_array)
        {
            for item in items {
                let item_modsig = extract_string(item, &["modsig", "sensingMediaModsig"])
                    .unwrap_or_else(|| "default".to_string());
                if !modsig.is_empty() && item_modsig != modsig {
                    continue;
                }
                if let Some(target_id) =
                    extract_string(item, &["targetId", "agnt_aid", "aid", "id"])
                {
                    if !target_ids.iter().any(|candidate| candidate == &target_id) {
                        target_ids.push(target_id);
                    }
                }
            }
        }
    }

    target_ids
}

fn tracked_event_filter() -> EventFilter {
    EventFilter::default()
        .event_type("agent.launch")
        .event_type("poi_command_applied")
        .event_type_prefix("action.")
        .event_type_prefix("sensor.")
        .event_type_prefix("communication.")
        .event_type_prefix("engagement.")
        .event_type_suffix(".add")
        .event_type_suffix(".remove")
        .event_type_suffix(".update")
        .event_type_suffix(".updated")
}

fn mark_runtime_entity_released(state: &mut SimulationState, agent_id: &str) {
    state.launched_entities.insert(agent_id.to_string());
    if let Some(entity) = state
        .runtime_entity_catalog
        .entities
        .iter_mut()
        .find(|entity| entity.entity_id == agent_id)
    {
        entity.payload["mounted"] = json!(false);
        entity.payload["releasedFromParent"] = json!(true);
        entity.payload["releasedAtTimestampMs"] = json!(unix_timestamp_millis());
    }
}

fn apply_action_result_kinematics(
    state: &mut SimulationState,
    agent_id: &str,
    result_state: &Value,
    timestamp_ms: i64,
) {
    let Ok(kinematics) = serde_json::from_value::<EntityKinematics>(result_state.clone()) else {
        return;
    };
    let Some(entity) = state
        .runtime_entity_catalog
        .entities
        .iter_mut()
        .find(|entity| entity.entity_id == agent_id)
    else {
        return;
    };

    entity.payload["position_meters"] = json!(kinematics.position_meters);
    entity.payload["velocity_mps"] = json!(kinematics.velocity_mps);
    entity.payload["attitude_deg"] = json!(kinematics.attitude_deg);
    entity.payload["rtLon"] = json!(kinematics.position_meters[0]);
    entity.payload["rtLat"] = json!(kinematics.position_meters[1]);
    entity.payload["rtHgt"] = json!(kinematics.position_meters[2]);
    entity.payload["lastMotionTimestampMs"] = json!(timestamp_ms);
    if let Some(speed) = kinematics.scalar_speed_mps {
        entity.payload["scalar_speed_mps"] = json!(speed);
    }
}

fn anchor_launch_route_to_release_point(
    state: &mut SimulationState,
    agent_id: &str,
    params: &Value,
) {
    let Some(entity) = state
        .runtime_entity_catalog
        .entities
        .iter_mut()
        .find(|entity| entity.entity_id == agent_id)
    else {
        return;
    };
    let Some(release_position) = release_position_from_payload(&entity.payload) else {
        return;
    };
    anchor_launch_route_in_payload(&mut entity.payload, params, release_position);
}

fn release_position_from_payload(payload: &Value) -> Option<[f64; 3]> {
    extract_vec3(payload, "position_meters").or_else(|| {
        let lon = extract_f64(payload, &["rtLon", "lon", "lng", "longitude"])?;
        let lat = extract_f64(payload, &["rtLat", "lat", "latitude"])?;
        let hgt = extract_f64(payload, &["rtHgt", "hgt", "altitude"]).unwrap_or(0.0);
        Some([lon, lat, hgt])
    })
}

fn anchor_launch_route_in_payload(payload: &mut Value, params: &Value, release_position: [f64; 3]) {
    let route_keywords = launch_route_keywords(params);
    let target_position = launch_target_position(params);
    let Some(groups) = payload.get_mut("waypoints").and_then(Value::as_array_mut) else {
        return;
    };

    let mut updated_any = false;
    for group in groups.iter_mut() {
        if !route_keywords.is_empty()
            && !route_keywords
                .iter()
                .any(|keyword| waypoint_group_matches_keyword(group, keyword))
        {
            continue;
        }
        if anchor_waypoint_group(group, release_position, target_position) {
            updated_any = true;
        }
    }

    if !updated_any && route_keywords.is_empty() {
        if let Some(group) = groups.iter_mut().find(|group| {
            group
                .get("wps")
                .and_then(Value::as_array)
                .is_some_and(|wps| !wps.is_empty())
        }) {
            anchor_waypoint_group(group, release_position, target_position);
        }
    }
}

fn launch_route_keywords(params: &Value) -> Vec<String> {
    let mut keywords = Vec::new();
    if let Some(object) = params.as_object() {
        for (key, value) in object {
            if key == "LaunchWpk" || key.starts_with("LaunchWpk") || key == "launchRouteKeyword" {
                if let Some(keyword) = value_to_nonempty_string(value) {
                    keywords.push(keyword);
                }
            }
        }
    }
    keywords.sort();
    keywords.dedup();
    keywords
}

fn value_to_nonempty_string(value: &Value) -> Option<String> {
    match value {
        Value::String(text) if !text.trim().is_empty() => Some(text.clone()),
        Value::Number(number) => Some(number.to_string()),
        Value::Array(items) => items.iter().find_map(value_to_nonempty_string),
        _ => None,
    }
}

fn launch_target_position(params: &Value) -> Option<[f64; 3]> {
    let lon = extract_f64(
        params,
        &[
            "TargetLoc_lon",
            "target_lon",
            "target_longitude",
            "lon",
            "longitude",
        ],
    )?;
    let lat = extract_f64(
        params,
        &[
            "TargetLoc_lat",
            "target_lat",
            "target_latitude",
            "lat",
            "latitude",
        ],
    )?;
    let hgt = extract_f64(
        params,
        &[
            "TargetLoc_hgt",
            "target_hgt",
            "target_altitude",
            "hgt",
            "altitude",
        ],
    )
    .unwrap_or(0.0);
    Some([lon, lat, hgt])
}

fn waypoint_group_matches_keyword(group: &Value, keyword: &str) -> bool {
    ["wpsKeyword", "waypointsKeyword", "keyword", "routeKeyword"]
        .iter()
        .any(|key| group.get(*key).and_then(Value::as_str) == Some(keyword))
}

fn anchor_waypoint_group(
    group: &mut Value,
    release_position: [f64; 3],
    target_position: Option<[f64; 3]>,
) -> bool {
    let Some(points) = group.get_mut("wps").and_then(Value::as_array_mut) else {
        return false;
    };
    if points.is_empty() {
        return false;
    }

    update_waypoint_core_position(&mut points[0], release_position);
    if let Some(target_position) = target_position {
        if let Some(last_point) = points.last_mut() {
            update_waypoint_core_position(last_point, target_position);
        }
    }
    true
}

fn update_waypoint_core_position(point: &mut Value, position: [f64; 3]) {
    let Some(core) = point.get_mut("wpsCore").and_then(Value::as_array_mut) else {
        return;
    };
    while core.len() < 3 {
        core.push(json!(0.0));
    }
    core[0] = json!(position[0]);
    core[1] = json!(position[1]);
    core[2] = json!(position[2]);
}

fn seed_release_kinematics(
    state: &SimulationState,
    bindings: &gaeactor_model_sdk::AgentPluginSet,
    binding_indexes: &[usize],
    agent_id: &str,
    runtime_states: &mut BTreeMap<String, Value>,
) {
    let Some(entity) = state
        .runtime_entity_catalog
        .entities
        .iter()
        .find(|entity| entity.entity_id == agent_id)
    else {
        return;
    };
    let mounted = entity
        .payload
        .get("mounted")
        .and_then(Value::as_bool)
        .unwrap_or(false)
        || entity
            .payload
            .get("asmParentPath")
            .and_then(Value::as_str)
            .is_some_and(|path| path.contains('/'));
    let released = entity
        .payload
        .get("releasedFromParent")
        .and_then(Value::as_bool)
        .unwrap_or(false)
        || state.launched_entities.contains(agent_id);
    if !mounted || released {
        return;
    }

    let position = extract_vec3(&entity.payload, "position_meters").or_else(|| {
        let lon = extract_f64(&entity.payload, &["rtLon", "lon", "lng", "longitude"])?;
        let lat = extract_f64(&entity.payload, &["rtLat", "lat", "latitude"])?;
        let hgt = extract_f64(&entity.payload, &["rtHgt", "hgt", "altitude"]).unwrap_or(0.0);
        Some([lon, lat, hgt])
    });
    let Some(position) = position else {
        return;
    };
    let attitude = extract_vec3(&entity.payload, "attitude_deg").unwrap_or_else(|| {
        [
            0.0,
            0.0,
            extract_f64(&entity.payload, &["azimuth", "headingDeg", "heading"]).unwrap_or(0.0),
        ]
    });

    for index in binding_indexes {
        let Some(binding) = bindings.bindings.get(*index) else {
            continue;
        };
        if binding.plugin_kind != PluginKind::Dynamics {
            continue;
        }
        let binding_key = binding_storage_key(binding, *index);
        let metadata = runtime_states
            .get(&binding_key)
            .and_then(|state| state.get("metadata"))
            .cloned()
            .unwrap_or_else(|| json!({}));
        runtime_states.insert(
            binding_key,
            json!({
                "entity_id": agent_id,
                "position_meters": position,
                "velocity_mps": [0.0, 0.0, 0.0],
                "attitude_deg": attitude,
                "scalar_speed_mps": 0.0,
                "metadata": metadata,
            }),
        );
    }
}

fn merge_action_metadata(metadata: &Value, params: &Value) -> Value {
    let mut merged = match metadata {
        Value::Object(map) => map.clone(),
        _ => serde_json::Map::new(),
    };
    merged.insert("params".to_string(), params.clone());
    Value::Object(merged)
}

fn extract_vec3(value: &Value, key: &str) -> Option<[f64; 3]> {
    let items = value.get(key)?.as_array()?;
    if items.len() < 3 {
        return None;
    }
    Some([
        value_as_f64(&items[0])?,
        value_as_f64(&items[1])?,
        value_as_f64(&items[2])?,
    ])
}

fn value_as_f64(value: &Value) -> Option<f64> {
    match value {
        Value::Number(number) => number.as_f64(),
        Value::String(text) => text.parse::<f64>().ok(),
        _ => None,
    }
}

fn find_known_entity<'a>(state: &'a SimulationState, entity_id: &str) -> Option<&'a EntityRecord> {
    state
        .runtime_entity_catalog
        .entities
        .iter()
        .find(|entity| entity.entity_id == entity_id)
        .or_else(|| {
            state
                .entity_catalog
                .entities
                .iter()
                .find(|entity| entity.entity_id == entity_id)
        })
}

fn find_sensing_media<'a>(payload: &'a Value, sensingmedia_id: &str) -> Option<&'a Value> {
    payload
        .get("fldmds")
        .and_then(Value::as_array)
        .into_iter()
        .flatten()
        .flat_map(|field_mode| {
            field_mode
                .get("smds")
                .and_then(Value::as_array)
                .into_iter()
                .flatten()
        })
        .find(|item| {
            extract_string(item, &["fldid", "sensingmediaId", "sensingMediaId", "id"]).as_deref()
                == Some(sensingmedia_id)
        })
        .or_else(|| {
            payload
                .get("fldmds")
                .and_then(Value::as_array)
                .and_then(|items| items.first())
                .and_then(|field_mode| field_mode.get("smds"))
                .and_then(Value::as_array)
                .and_then(|items| items.first())
        })
}

fn entity_position(payload: Option<&Value>) -> (f64, f64, f64, i32) {
    let Some(payload) = payload else {
        return (0.0, 0.0, 0.0, 0);
    };

    (
        extract_f64(payload, &["lon", "longitude", "blon", "rtLon"]).unwrap_or_default(),
        extract_f64(payload, &["lat", "latitude", "blat", "rtLat"]).unwrap_or_default(),
        extract_f64(payload, &["hgt", "height", "bhgt", "rtHgt"]).unwrap_or_default(),
        extract_i32(payload, &["ref", "bref", "coordinateRef"]).unwrap_or_default(),
    )
}

fn build_sensing_coordinates(
    center_lng: f64,
    center_lat: f64,
    center_hgt: f64,
    center_ref: i32,
    radius_meters: f64,
    segments: usize,
) -> Vec<AgentSensingCoordinateSnapshot> {
    let segments = segments.max(3);
    let lat_scale = if center_lat.abs() >= 89.9 {
        1.0
    } else {
        center_lat.to_radians().cos().abs().max(0.1)
    };
    let radius_deg = radius_meters.max(1.0) / 111_000.0;

    (0..segments)
        .map(|index| {
            let angle = TAU * (index as f64 / segments as f64);
            let lng = center_lng + (radius_deg * angle.cos() / lat_scale);
            let lat = center_lat + radius_deg * angle.sin();

            AgentSensingCoordinateSnapshot {
                lng,
                lat,
                hgt: center_hgt,
                ref_id: center_ref,
                loss: 0.0,
                gain: 0.0,
                powergained: 0.0,
            }
        })
        .collect()
}

fn extract_string(value: &Value, keys: &[&str]) -> Option<String> {
    keys.iter().find_map(|key| {
        value.get(*key).and_then(|item| match item {
            Value::Null => None,
            Value::String(text) => Some(text.clone()),
            Value::Number(number) => Some(number.to_string()),
            Value::Bool(flag) => Some(flag.to_string()),
            _ => None,
        })
    })
}

fn extract_f64(value: &Value, keys: &[&str]) -> Option<f64> {
    keys.iter().find_map(|key| {
        value.get(*key).and_then(|item| match item {
            Value::Number(number) => number.as_f64(),
            Value::String(text) => text.parse::<f64>().ok(),
            _ => None,
        })
    })
}

fn extract_i32(value: &Value, keys: &[&str]) -> Option<i32> {
    keys.iter().find_map(|key| {
        value.get(*key).and_then(|item| match item {
            Value::Number(number) => number.as_i64().and_then(|raw| i32::try_from(raw).ok()),
            Value::String(text) => text.parse::<i32>().ok(),
            _ => None,
        })
    })
}
