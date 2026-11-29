use gaeactor_core::{
    AgentBatch, AgentPatternStatus, AgentRuntimeState, BuildingInput, ControlStateSnapshot,
    EngineStatus, ExperimentCommand, ExperimentDataCommand, FormationMemberSnapshot,
    FormationSnapshot, ProgressCommand, ReviewSummary, RuntimePatternCommand, RuntimeQueryCommand,
    WeatherInput,
};
use gaeactor_dynamics::EntityKinematics;
use gaeactor_entity::EntityRecord;
use gaeactor_event::EventBatch;
use gaeactor_model_sdk::PluginExecutionContext;
use gaeactor_replay::{ReplayRecorder, ReviewSession};
use gaeactor_transmit::TransmissionChannel;
use serde_json::{Value, json};
use std::{collections::BTreeSet, time::Duration};

use crate::{
    communication::communication_endpoints_from_payload,
    scene_config::resolve_experiment_scene_config,
    script_compat::{
        DoctrineActionInvocation, build_design_ooda_catalog, build_runtime_ooda_catalog,
        doctrine_action_invocations, doctrine_items as script_doctrine_items,
        ooda_effect_events_for_spatial_event, rebuild_script_inventory,
    },
    spatial::{PROPAGATOR_FSPPGTL_P2P, SensorRegistration, WAVE_USAGE_DETECTION},
    state::{EngagementState, LinkEffectState, SharedSimulationRuntime, SimulationState},
    support::{
        normalize_positive_speed, plugin_kind_label, total_action_template_count,
        total_plugin_binding_count, total_runtime_plugin_state_count, unix_timestamp_millis,
        unix_timestamp_seconds,
    },
};

impl SharedSimulationRuntime {
    pub fn backend_status(&self) -> String {
        if let Some(payload) = self.latest_runtime_state_payload() {
            if let Some(status) = payload.get("status").and_then(Value::as_str) {
                return status.to_string();
            }
        }

        self.inner
            .read()
            .expect("simulation state poisoned")
            .status
            .as_backend_status()
            .to_string()
    }

    pub fn start_experiment(&self, command: ExperimentCommand) {
        let mut state = self.inner.write().expect("simulation state poisoned");
        let start_ts = unix_timestamp_seconds();
        Self::stop_tick_loop_locked(&mut state);
        state.active_sim_id = Some(command.doe_inst_signature.clone());
        state.status = EngineStatus::Running;
        state.last_experiment = Some(command.clone());
        state.last_process_ctrlparam = Some("start".to_string());
        state.cycle_count = 0;
        reset_runtime_transients(&mut state);
        state.review_list.push(ReviewSummary {
            simid: command.doe_inst_signature.clone(),
            i_time_stamp_start: start_ts,
        });

        let simid = state.active_sim_id.clone();
        Self::push_event(
            &mut state,
            "experiment_started",
            simid.clone(),
            json!({
                "doeConfigSig": command.doe_config_sig,
                "doeInstSignature": command.doe_inst_signature,
                "operate": command.operate,
            }),
        );
        self.start_tick_loop_locked(&mut state);
        Self::publish_runtime_state(&mut state);
    }

    pub fn restart_active_experiment(&self) -> Result<(), String> {
        let mut state = self.inner.write().expect("simulation state poisoned");
        let Some(command) = state.last_experiment.clone() else {
            return Err("no cached experiment is available to restart".to_string());
        };

        let start_ts = unix_timestamp_seconds();
        Self::stop_tick_loop_locked(&mut state);
        state.event_log = EventBatch::default();
        state.replay_recorder = ReplayRecorder::default();
        state.review_session = ReviewSession::default();
        state.spatial_index = Default::default();
        state.communication_index = Default::default();
        state.smd_effects.clear();
        state.engagement_states.clear();
        state.link_effects.clear();
        state.launched_entities.clear();
        state.runtime_patterns.clear();
        Self::rebuild_runtime_catalogs(&mut state);
        Self::rebuild_runtime_plugin_catalogs(&mut state);
        Self::rebuild_runtime_action_catalogs(&mut state);
        state.runtime_ooda_catalog =
            build_runtime_ooda_catalog(&state.runtime_entity_catalog, &state.design_ooda_catalog);

        let backend_status = EngineStatus::Running.as_backend_status().to_string();
        let restored_patterns = state
            .runtime_pattern_catalog
            .values()
            .map(|pattern| {
                (
                    pattern.pattern_sig.clone(),
                    AgentRuntimeState {
                        agent_runtime_id: pattern.pattern_sig.clone(),
                        agents_id: pattern
                            .pattern_agents
                            .iter()
                            .map(|agent| agent.agent_id.clone())
                            .collect(),
                        operate_status: backend_status.clone(),
                        operate_error: None,
                    },
                )
            })
            .collect::<Vec<_>>();
        for (pattern_sig, runtime_state) in restored_patterns {
            state.runtime_patterns.insert(pattern_sig, runtime_state);
        }

        state.active_sim_id = Some(command.doe_inst_signature.clone());
        state.status = EngineStatus::Running;
        state.last_process_ctrlparam = Some("start".to_string());
        state.cycle_count = 0;
        state.review_list.push(ReviewSummary {
            simid: command.doe_inst_signature.clone(),
            i_time_stamp_start: start_ts,
        });
        sync_spatial_index(&mut state);
        sync_communication_index(&mut state);

        let simid = state.active_sim_id.clone();
        Self::push_event(
            &mut state,
            "experiment_restarted",
            simid.clone(),
            json!({
                "doeConfigSig": command.doe_config_sig,
                "doeInstSignature": command.doe_inst_signature,
                "operate": command.operate,
            }),
        );
        let launch_events = state.last_doctrine_launch_events.clone();
        for launch_event in launch_events {
            Self::push_event(&mut state, "agent.launch", simid.clone(), launch_event);
        }
        self.start_tick_loop_locked(&mut state);
        Self::publish_runtime_state(&mut state);
        Ok(())
    }

    pub fn ingest_agents(&self, batch: AgentBatch) {
        let mut state = self.inner.write().expect("simulation state poisoned");
        let records = batch
            .agents
            .into_iter()
            .map(|agent| EntityRecord {
                entity_id: agent.entity_id,
                entity_kind: agent.entity_kind,
                payload: agent.payload,
            })
            .collect();
        state.entity_catalog.replace_all(records);
        state.design_plugin_catalog = Self::build_design_plugin_catalog(&state.entity_catalog);
        state.design_action_catalog = Self::build_design_action_catalog(&state.entity_catalog);
        state.design_ooda_catalog = build_design_ooda_catalog(&state.entity_catalog);
        Self::rebuild_runtime_plugin_catalogs(&mut state);
        Self::rebuild_runtime_action_catalogs(&mut state);
        state.runtime_ooda_catalog =
            build_runtime_ooda_catalog(&state.runtime_entity_catalog, &state.design_ooda_catalog);
        rebuild_script_inventory(&mut state);

        let agent_count = state.entity_catalog.count();
        let agent_kinds = state.entity_catalog.by_kind();
        let plugin_template_count = state.design_plugin_catalog.len();
        let runtime_plugin_agent_count = state.runtime_plugin_catalog.len();
        let runtime_plugin_binding_count =
            total_plugin_binding_count(&state.runtime_plugin_catalog);
        let action_template_count = total_action_template_count(&state.design_action_catalog);
        let runtime_action_agent_count = state.runtime_action_catalog.len();
        let runtime_ooda_agent_count = state.runtime_ooda_catalog.len();
        let script_coverage = state.script_inventory.snapshot();

        let simid = state.active_sim_id.clone();
        Self::push_event(
            &mut state,
            "agents_ingested",
            simid,
            json!({
                "agentCount": agent_count,
                "agentKinds": agent_kinds,
                "pluginTemplateCount": plugin_template_count,
                "runtimePluginAgentCount": runtime_plugin_agent_count,
                "runtimePluginBindingCount": runtime_plugin_binding_count,
                "actionTemplateCount": action_template_count,
                "runtimeActionAgentCount": runtime_action_agent_count,
                "runtimeOodaAgentCount": runtime_ooda_agent_count,
                "scriptCoverage": script_coverage,
            }),
        );
        Self::publish_runtime_state(&mut state);
    }

    pub fn ingest_runtime_pattern(&self, command: RuntimePatternCommand) -> AgentRuntimeState {
        let mut state = self.inner.write().expect("simulation state poisoned");
        let pattern_sig = command.pattern_sig.clone();
        let pattern_name = command.pattern_name.clone();
        let runtime_state = AgentRuntimeState {
            agent_runtime_id: pattern_sig.clone(),
            agents_id: command
                .pattern_agents
                .iter()
                .map(|agent| agent.agent_id.clone())
                .collect(),
            operate_status: state.status.as_backend_status().to_string(),
            operate_error: None,
        };

        state.last_runtime_pattern = Some(command.clone());
        state
            .runtime_pattern_catalog
            .insert(pattern_sig.clone(), command);
        state.runtime_patterns.insert(
            runtime_state.agent_runtime_id.clone(),
            runtime_state.clone(),
        );
        Self::rebuild_runtime_catalogs(&mut state);
        Self::rebuild_runtime_plugin_catalogs(&mut state);
        Self::rebuild_runtime_action_catalogs(&mut state);
        state.runtime_ooda_catalog =
            build_runtime_ooda_catalog(&state.runtime_entity_catalog, &state.design_ooda_catalog);
        reset_runtime_transients(&mut state);

        let runtime_agent_count = state.runtime_entity_catalog.count();
        let timeline_count = state.timeline_catalog.len();
        let runtime_plugin_agent_count = state.runtime_plugin_catalog.len();
        let runtime_plugin_binding_count =
            total_plugin_binding_count(&state.runtime_plugin_catalog);
        let runtime_plugin_state_count =
            total_runtime_plugin_state_count(&state.runtime_plugin_states);
        let runtime_action_agent_count = state.runtime_action_catalog.len();
        let runtime_ooda_agent_count = state.runtime_ooda_catalog.len();
        let action_template_count = total_action_template_count(&state.design_action_catalog);

        let simid = state.active_sim_id.clone();
        Self::push_event(
            &mut state,
            "runtime_pattern_ingested",
            simid.clone(),
            json!({
                "patternSig": pattern_sig,
                "patternName": pattern_name,
                "patternAgentCount": runtime_agent_count,
                "timelineCount": timeline_count,
                "runtimePluginAgentCount": runtime_plugin_agent_count,
                "runtimePluginBindingCount": runtime_plugin_binding_count,
                "runtimePluginStateCount": runtime_plugin_state_count,
                "actionTemplateCount": action_template_count,
                "runtimeActionAgentCount": runtime_action_agent_count,
                "runtimeOodaAgentCount": runtime_ooda_agent_count,
            }),
        );

        Self::publish_message(
            &mut state,
            TransmissionChannel::RuntimeControl,
            simid,
            json!({
                "patternSig": runtime_state.agent_runtime_id,
                "agentsId": runtime_state.agents_id,
                "operateStatus": runtime_state.operate_status,
            }),
        );

        self.start_tick_loop_locked(&mut state);
        Self::publish_runtime_state(&mut state);
        runtime_state
    }

    pub fn query_runtime_pattern(&self, command: RuntimeQueryCommand) -> AgentPatternStatus {
        let state = self.inner.read().expect("simulation state poisoned");

        let agent_runtime = if command.agent_runtime_ids.is_empty() {
            state.runtime_patterns.values().cloned().collect()
        } else {
            command
                .agent_runtime_ids
                .into_iter()
                .filter_map(|id| state.runtime_patterns.get(&id).cloned())
                .collect()
        };

        AgentPatternStatus {
            agent_runtime,
            socket_url: Some(format!(
                "ws://127.0.0.1:18080/runtime/{}",
                state
                    .active_sim_id
                    .clone()
                    .unwrap_or_else(|| "default".to_string())
            )),
        }
    }

    pub fn ingest_weather(&self, _input: WeatherInput) {
        let mut state = self.inner.write().expect("simulation state poisoned");
        state.weather_count += 1;
        let weather_count = state.weather_count;

        let simid = state.active_sim_id.clone();
        Self::push_event(
            &mut state,
            "weather_ingested",
            simid,
            json!({ "weatherCount": weather_count }),
        );
        Self::publish_runtime_state(&mut state);
    }

    pub fn ingest_experiment_config(&self, payload: Value) -> Result<(), String> {
        let mut state = self.inner.write().expect("simulation state poisoned");
        let scene_config =
            resolve_experiment_scene_config(&payload, state.active_sim_id.as_deref())?;

        state.scene_definition = Some(scene_config.scene_definition.clone());
        state.unit_policy = Some(scene_config.unit_policy.clone());
        state.last_experiment_config = Some(payload);

        let simid = state.active_sim_id.clone();
        Self::push_event(
            &mut state,
            "experiment_config_ingested",
            simid,
            json!({
                "sceneId": scene_config.scene_definition.scene_id,
                "coordinateReference": scene_config.scene_definition.coordinate_reference,
                "distanceUnit": scene_config.unit_policy.distance_unit,
                "angleUnit": scene_config.unit_policy.angle_unit,
                "velocityUnit": scene_config.unit_policy.velocity_unit,
            }),
        );
        Self::publish_runtime_state(&mut state);
        Ok(())
    }

    pub fn ingest_experiment_data(&self, command: ExperimentDataCommand) {
        let doctrine_launch_events = command
            .data
            .get("doctrinesDto")
            .map(parse_doctrine_launch_events)
            .unwrap_or_default();
        let mut state = self.inner.write().expect("simulation state poisoned");
        let top_level_keys = command
            .data
            .as_object()
            .map(|object| object.keys().cloned().collect::<Vec<_>>())
            .unwrap_or_default();
        state.experiment_data = Some(command.data);
        if !doctrine_launch_events.is_empty() {
            state.last_doctrine_launch_events = doctrine_launch_events.clone();
        }

        let simid = state.active_sim_id.clone();
        Self::push_event(
            &mut state,
            "experiment_data_ingested",
            simid.clone(),
            json!({
                "topLevelKeys": top_level_keys,
            }),
        );
        for launch_event in doctrine_launch_events {
            Self::push_event(&mut state, "agent.launch", simid.clone(), launch_event);
        }
        Self::publish_runtime_state(&mut state);
    }

    pub fn ingest_building(&self, _input: BuildingInput) {
        let mut state = self.inner.write().expect("simulation state poisoned");
        state.building_count += 1;
        let building_count = state.building_count;

        let simid = state.active_sim_id.clone();
        Self::push_event(
            &mut state,
            "buildings_ingested",
            simid,
            json!({ "buildingCount": building_count }),
        );
        Self::publish_runtime_state(&mut state);
    }

    pub fn ingest_doctrine(&self, payload: Value) {
        let doctrine_count = count_doctrines(&payload).max(1);
        let launch_events = parse_doctrine_launch_events(&payload);
        let doctrine_items = script_doctrine_items(&payload);
        let action_invocations = doctrine_action_invocations(&payload);
        let mut state = self.inner.write().expect("simulation state poisoned");
        state.doctrine_count = doctrine_count;
        state.doctrine_catalog = doctrine_items;
        state.last_doctrine_launch_events = launch_events.clone();
        rebuild_script_inventory(&mut state);
        let doctrine_count = state.doctrine_count;
        let script_coverage = state.script_inventory.snapshot();

        let simid = state.active_sim_id.clone();
        Self::push_event(
            &mut state,
            "doctrine_ingested",
            simid.clone(),
            json!({
                "doctrineCount": doctrine_count,
                "launchEventCount": launch_events.len(),
                "actionInvocationCount": action_invocations.len(),
                "scriptCoverage": script_coverage,
            }),
        );
        for invocation in action_invocations {
            let action_keyword = invocation.action_keyword.clone();
            let resolved_agent_id = invocation.resolved_agent_id.clone();
            let input_var_text = invocation.input_var.to_string();
            let metadata = json!({
                "doctrineSig": invocation.doctrine_sig.clone(),
                "doctrineKeyword": invocation.doctrine_keyword.clone(),
                "doctrineName": invocation.doctrine_name.clone(),
                "ownerAgentId": invocation.owner_agent_id.clone(),
                "subject": invocation.subject.clone(),
                "timeOffset": invocation.time_offset,
                "inputVar": invocation.input_var.clone(),
            });
            if doctrine_action_waits_for_runtime_context(&invocation) {
                let reason = doctrine_action_defer_reason(&invocation);
                Self::push_event(
                    &mut state,
                    "action.deferred",
                    simid.clone(),
                    json!({
                        "source": "doctrine",
                        "keyword": action_keyword,
                        "reason": reason,
                        "metadata": metadata,
                    }),
                );
                continue;
            }
            if let Some(agent_id) = resolved_agent_id {
                let parameter = gaeactor_core::PoiCommandParameter {
                    axn_keyword: action_keyword,
                    axn_vars: vec![input_var_text],
                };
                Self::apply_action_parameter_locked(
                    &mut state,
                    simid.clone(),
                    "doctrine",
                    &agent_id,
                    parameter,
                    metadata,
                );
            } else {
                Self::push_event(
                    &mut state,
                    "action.deferred",
                    simid.clone(),
                    json!({
                        "source": "doctrine",
                        "keyword": action_keyword,
                        "reason": "pending_selector_resolution",
                        "metadata": metadata,
                    }),
                );
            }
        }
        Self::publish_runtime_state(&mut state);
    }

    pub fn ingest_formation(&self, payload: Value) {
        let mut state = self.inner.write().expect("simulation state poisoned");
        let formations = parse_formations_payload(&payload);
        for formation in formations {
            state
                .formation_catalog
                .insert(formation.formation_sig.clone(), formation);
        }
        state.formation_count = state.formation_catalog.len();
        let formation_count = state.formation_count;
        let formation_sigs = state.formation_catalog.keys().cloned().collect::<Vec<_>>();

        let simid = state.active_sim_id.clone();
        Self::push_event(
            &mut state,
            "formation_ingested",
            simid,
            json!({
                "formationCount": formation_count,
                "formationSigs": formation_sigs,
            }),
        );
        Self::publish_runtime_state(&mut state);
    }

    pub fn apply_progress(&self, command: ProgressCommand) -> ControlStateSnapshot {
        let mut state = self.inner.write().expect("simulation state poisoned");
        state.active_sim_id = command.simid.or_else(|| state.active_sim_id.clone());
        let mut response = ControlStateSnapshot {
            ctrltype: command.ctrltype.clone(),
            ctrlparam: command.ctrlparam.clone(),
            ctrlparam_status: None,
        };

        if command.ctrltype == "prgctrl" {
            match normalize_positive_speed(&command.ctrlparam) {
                Some(speed) => {
                    state.runtime_speed = speed;
                    state.tick_interval_ms = tick_interval_ms_for_speed(speed);
                    response.ctrlparam_status = Some("ok".to_string());
                }
                None => {
                    response.ctrlparam_status = Some("failed invalid speed".to_string());
                }
            }
        } else {
            state.last_process_ctrlparam = Some(command.ctrlparam.clone());
            state.status = match command.ctrlparam.as_str() {
                "pause" => EngineStatus::Paused,
                "resume" | "start" => EngineStatus::Running,
                "stop" => EngineStatus::Stopped,
                _ => state.status,
            };
        }

        let simid = state.active_sim_id.clone();
        let active_sim_id = state.active_sim_id.clone();
        let runtime_speed = state.runtime_speed;
        Self::publish_message(
            &mut state,
            TransmissionChannel::RuntimeControl,
            simid.clone(),
            json!({
                "ctrltype": command.ctrltype,
                "ctrlparam": command.ctrlparam,
                "simid": active_sim_id,
                "runtimeSpeed": runtime_speed,
            }),
        );
        let backend_status = state.status.as_backend_status().to_string();
        Self::push_event(
            &mut state,
            "progress_applied",
            simid,
            json!({
                "ctrltype": command.ctrltype,
                "ctrlparam": command.ctrlparam,
                "status": backend_status,
                "runtimeSpeed": runtime_speed,
            }),
        );

        if response.ctrltype == "prgctrl" && response.ctrlparam_status.as_deref() == Some("ok") {
            self.restart_tick_loop_locked(&mut state);
        } else {
            match response.ctrlparam.as_str() {
                "pause" | "stop" => Self::stop_tick_loop_locked(&mut state),
                "resume" | "start" => self.start_tick_loop_locked(&mut state),
                _ => {}
            }
        }

        Self::publish_runtime_state(&mut state);
        response
    }

    pub(crate) fn stop_tick_loop_locked(state: &mut SimulationState) {
        if let Some(handle) = state.tick_handle.take() {
            handle.abort();
        }
    }

    pub(crate) fn start_tick_loop_locked(&self, state: &mut SimulationState) {
        if state.tick_interval_ms == 0
            || state.status != EngineStatus::Running
            || state.runtime_plugin_catalog.is_empty()
            || state.tick_handle.is_some()
        {
            return;
        }

        let Some(handle) = tokio::runtime::Handle::try_current().ok() else {
            return;
        };

        let runtime = self.clone();
        let interval_ms = state.tick_interval_ms;
        state.tick_handle = Some(handle.spawn(async move {
            let mut ticker = tokio::time::interval(Duration::from_millis(interval_ms));
            loop {
                ticker.tick().await;
                if !runtime.run_tick_cycle(interval_ms) {
                    break;
                }
            }
        }));
    }

    pub(crate) fn restart_tick_loop_locked(&self, state: &mut SimulationState) {
        Self::stop_tick_loop_locked(state);
        self.start_tick_loop_locked(state);
    }

    fn run_tick_cycle(&self, configured_interval_ms: u64) -> bool {
        let mut state = self.inner.write().expect("simulation state poisoned");
        if state.status != EngineStatus::Running
            || state.tick_interval_ms == 0
            || state.tick_interval_ms != configured_interval_ms
            || state.runtime_plugin_catalog.is_empty()
        {
            return false;
        }

        state.cycle_count += 1;
        let cycle_count = state.cycle_count;
        let simid = state.active_sim_id.clone();
        let delta_seconds = tick_delta_seconds(state.tick_interval_ms, state.runtime_speed);
        let timestamp_ms = unix_timestamp_millis();
        let runtime_plugin_catalog = state.runtime_plugin_catalog.clone();
        let mut plugin_tick_events = Vec::new();
        let mut movement_events = Vec::new();

        for (entity_id, bindings) in runtime_plugin_catalog {
            if is_runtime_entity_mounted(&state, &entity_id) {
                continue;
            }
            let entity_payload = state
                .runtime_entity_catalog
                .entities
                .iter()
                .find(|entity| entity.entity_id == entity_id)
                .map(|entity| entity.payload.clone())
                .unwrap_or(Value::Null);
            let mut plugin_states = state
                .runtime_plugin_states
                .get(&entity_id)
                .cloned()
                .unwrap_or_default();

            if let Some(waypoints) = extract_waypoints(&entity_payload) {
                state.dynamics_host.update_waypoints(
                    &bindings,
                    &mut plugin_states,
                    &entity_id,
                    &waypoints,
                );
            }

            let context = PluginExecutionContext {
                sim_id: simid.clone(),
                entity_id: entity_id.clone(),
                entity_kind: bindings.entity_kind.clone(),
                delta_seconds,
                timestamp_ms,
            };
            let results = match state.dynamics_host.execute_default_cycle(
                &bindings,
                &plugin_states,
                &context,
                None,
            ) {
                Ok(results) => results,
                Err(error) => {
                    Self::push_event(
                        &mut state,
                        "agent.movement_failed",
                        simid.clone(),
                        json!({
                            "agentId": entity_id,
                            "cycleCount": cycle_count,
                            "error": error.to_string(),
                        }),
                    );
                    continue;
                }
            };

            let mut kinematics = None;
            for result in results {
                plugin_states.insert(result.binding_key.clone(), result.state.clone());
                if kinematics.is_none() {
                    kinematics =
                        serde_json::from_value::<EntityKinematics>(result.state.clone()).ok();
                }
                for emitted_event in result.emitted_events {
                    plugin_tick_events.push(json!({
                        "agentId": entity_id,
                        "bindingKey": result.binding_key,
                        "pluginName": result.plugin_name,
                        "pluginKind": plugin_kind_label(result.plugin_kind),
                        "event": emitted_event,
                    }));
                }
            }

            state
                .runtime_plugin_states
                .insert(entity_id.clone(), plugin_states);

            if let Some(kinematics) = kinematics {
                apply_runtime_kinematics(
                    &mut state,
                    &entity_id,
                    &kinematics,
                    cycle_count,
                    timestamp_ms,
                );
                movement_events.push(json!({
                    "agentId": entity_id,
                    "cycleCount": cycle_count,
                    "positionMeters": kinematics.position_meters,
                    "velocityMps": kinematics.velocity_mps,
                    "attitudeDeg": kinematics.attitude_deg,
                    "scalarSpeedMps": kinematics.scalar_speed_mps,
                }));
            }
        }
        sync_mounted_child_entities(&mut state, cycle_count, timestamp_ms);

        for event in plugin_tick_events {
            Self::push_event(&mut state, "plugin_tick_emitted", simid.clone(), event);
        }
        for movement in movement_events {
            Self::push_event(&mut state, "agent.movement", simid.clone(), movement);
        }
        sync_spatial_index(&mut state);
        sync_communication_index(&mut state);
        for spatial_event in state.spatial_index.detect_events() {
            let source_position = spatial_source_position(&state, &spatial_event);
            let target_position = spatial_sensor_position(&state, &spatial_event);
            let previous_source_position = spatial_previous_source_position(&spatial_event);
            let event_payload = json!({
                "entityId": spatial_event.entity_id.clone(),
                "sensorId": spatial_event.sensor_id.clone(),
                "cycleCount": cycle_count,
                "sourcePosition": source_position.clone(),
                "targetPosition": target_position.clone(),
                "previousSourcePosition": previous_source_position,
                "observation": spatial_observation_payload(spatial_event.observation.as_ref()),
                "previousObservation": spatial_observation_payload(
                    spatial_event.previous_observation.as_ref()
                ),
            });
            Self::push_event(
                &mut state,
                &spatial_event.event_type,
                simid.clone(),
                event_payload,
            );
            let ooda_events = ooda_effect_events_for_spatial_event(
                &mut state,
                &spatial_event,
                cycle_count,
                source_position.clone(),
                target_position.clone(),
            );
            for (event_type, payload) in ooda_events {
                Self::push_event(&mut state, &event_type, simid.clone(), payload);
            }
            Self::process_engagement_spatial_event(
                &mut state,
                simid.clone(),
                &spatial_event,
                cycle_count,
                source_position,
                target_position,
            );
        }
        Self::publish_runtime_state(&mut state);
        true
    }
    fn process_engagement_spatial_event(
        state: &mut SimulationState,
        simid: Option<String>,
        spatial_event: &crate::spatial::SpatialEvent,
        cycle_count: u64,
        source_position: Value,
        target_position: Value,
    ) {
        let is_sensor_add = spatial_event.event_type == "sensor.add";
        let is_sensor_update = spatial_event.event_type == "sensor.update";
        if !is_sensor_add && !is_sensor_update {
            return;
        }
        let Some(observer_agent_id) = resolve_sensor_owner(state, &spatial_event.sensor_id) else {
            return;
        };
        if are_assembled_related(state, &observer_agent_id, &spatial_event.entity_id) {
            return;
        }
        if !is_hostile_observation(state, &observer_agent_id, &spatial_event.entity_id) {
            return;
        }
        if !agent_supports_action(state, &spatial_event.entity_id, "Launch") {
            return;
        }
        if !is_runtime_entity_deployed(state, &spatial_event.entity_id) {
            return;
        }

        Self::complete_engagement_if_applicable(
            state,
            simid.clone(),
            &observer_agent_id,
            &spatial_event.entity_id,
            cycle_count,
            &source_position,
            &target_position,
        );
        if is_sensor_update {
            Self::transmit_engagement_update_if_applicable(
                state,
                simid,
                &observer_agent_id,
                &spatial_event.entity_id,
                cycle_count,
                &source_position,
                &target_position,
            );
            return;
        }

        let invocations = doctrine_action_invocations(&json!({
            "doctrines": state.doctrine_catalog.clone(),
        }))
        .into_iter()
        .filter(|invocation| {
            invocation.owner_agent_id.as_deref() == Some(observer_agent_id.as_str())
        })
        .collect::<Vec<_>>();
        if invocations.is_empty() {
            return;
        }

        let target_assignment = invocations
            .iter()
            .find(|invocation| invocation.action_keyword == "TargetAllocFollow")
            .cloned();
        let selected_invocations = invocations
            .iter()
            .filter(|invocation| invocation.subject.as_deref() == Some("$$SelectedAgentId"))
            .cloned()
            .collect::<Vec<_>>();

        if let Some(launch_invocation) = selected_invocations
            .iter()
            .find(|invocation| invocation.action_keyword == "Launch")
        {
            let Some(effector_agent_id) =
                resolve_descendant_with_action(state, &observer_agent_id, "Launch")
            else {
                return;
            };
            let metadata = json!({
                "source": "sensor.add",
                "observerAgentId": observer_agent_id,
                "targetAgentId": spatial_event.entity_id,
                "selectedAgentId": effector_agent_id,
                "sensorId": spatial_event.sensor_id,
                "cycleCount": cycle_count,
                "sourcePosition": source_position.clone(),
                "targetPosition": target_position.clone(),
            });
            let mut delivered = true;
            if let Some(invocation) = target_assignment {
                Self::apply_doctrine_runtime_action(
                    state,
                    simid.clone(),
                    &observer_agent_id,
                    &invocation,
                    metadata.clone(),
                );
                delivered = Self::transmit_target_position(
                    state,
                    simid.clone(),
                    "sensor.add",
                    &observer_agent_id,
                    &effector_agent_id,
                    &spatial_event.entity_id,
                    cycle_count,
                    source_position.clone(),
                    target_position.clone(),
                );
            }
            if !delivered {
                Self::push_event(
                    state,
                    "engagement.intercept_failed",
                    simid,
                    json!({
                        "controllerAgentId": observer_agent_id,
                        "effectorAgentId": effector_agent_id,
                        "targetAgentId": spatial_event.entity_id,
                        "reason": "target_position_delivery_failed",
                        "cycleCount": cycle_count,
                    }),
                );
                return;
            }
            Self::apply_doctrine_runtime_action(
                state,
                simid.clone(),
                &effector_agent_id,
                launch_invocation,
                metadata.clone(),
            );
            Self::register_engagement(
                state,
                simid,
                &observer_agent_id,
                &effector_agent_id,
                &spatial_event.entity_id,
                cycle_count,
            );
            return;
        }

        if selected_invocations.is_empty() || target_assignment.is_none() {
            return;
        }
        let Some(effect_agent_id) = resolve_support_agent_with_action(
            state,
            &observer_agent_id,
            &spatial_event.entity_id,
            &["exeSuppres", "changeStatus"],
        ) else {
            return;
        };
        let metadata = json!({
            "source": "sensor.add",
            "observerAgentId": observer_agent_id,
            "targetAgentId": spatial_event.entity_id,
            "selectedAgentId": effect_agent_id,
            "sensorId": spatial_event.sensor_id,
            "cycleCount": cycle_count,
            "sourcePosition": source_position.clone(),
            "targetPosition": target_position.clone(),
        });
        if let Some(invocation) = target_assignment {
            Self::apply_doctrine_runtime_action(
                state,
                simid.clone(),
                &observer_agent_id,
                &invocation,
                metadata.clone(),
            );
        }
        let delivered = Self::transmit_target_position(
            state,
            simid.clone(),
            "sensor.add",
            &observer_agent_id,
            &effect_agent_id,
            &spatial_event.entity_id,
            cycle_count,
            source_position.clone(),
            target_position.clone(),
        );
        if !delivered {
            return;
        }
        for invocation in selected_invocations {
            Self::apply_doctrine_runtime_action(
                state,
                simid.clone(),
                &effect_agent_id,
                &invocation,
                metadata.clone(),
            );
        }
        if agent_supports_action(state, &effect_agent_id, "exeSuppres") {
            let suppression_invocation = DoctrineActionInvocation {
                action_keyword: "exeSuppres".to_string(),
                subject: Some("$$Self".to_string()),
                resolved_agent_id: Some(effect_agent_id.clone()),
                ..DoctrineActionInvocation::default()
            };
            Self::apply_doctrine_runtime_action(
                state,
                simid.clone(),
                &effect_agent_id,
                &suppression_invocation,
                metadata.clone(),
            );
            Self::register_link_effect(
                state,
                simid,
                &effect_agent_id,
                &observer_agent_id,
                &spatial_event.entity_id,
                cycle_count,
            );
        }
    }

    fn transmit_engagement_update_if_applicable(
        state: &mut SimulationState,
        simid: Option<String>,
        observer_agent_id: &str,
        observed_agent_id: &str,
        cycle_count: u64,
        source_position: &Value,
        target_position: &Value,
    ) {
        let updates = state
            .engagement_states
            .values()
            .filter(|engagement| {
                engagement.controller_agent_id == observer_agent_id
                    && engagement.target_agent_id == observed_agent_id
                    && !engagement.completed
            })
            .cloned()
            .collect::<Vec<_>>();

        for engagement in updates {
            Self::transmit_target_position(
                state,
                simid.clone(),
                "sensor.update",
                observer_agent_id,
                &engagement.effector_agent_id,
                observed_agent_id,
                cycle_count,
                source_position.clone(),
                target_position.clone(),
            );
        }
    }

    fn transmit_target_position(
        state: &mut SimulationState,
        simid: Option<String>,
        source: &str,
        source_agent_id: &str,
        target_agent_id: &str,
        observed_agent_id: &str,
        cycle_count: u64,
        source_position: Value,
        target_position: Value,
    ) -> bool {
        let blocked_agents = blocked_communication_agents(state);
        let delivery = state.communication_index.evaluate_delivery(
            source_agent_id,
            target_agent_id,
            &blocked_agents,
        );
        let delivered = delivery.delivered;
        let reason = delivery.reason.clone();
        Self::push_event(
            state,
            "communication.target_position_transmitted",
            simid.clone(),
            json!({
                "source": source,
                "sourceAgentId": source_agent_id,
                "targetAgentId": target_agent_id,
                "observedAgentId": observed_agent_id,
                "delivered": delivered,
                "blocked": delivery.blocked,
                "reason": reason,
                "cycleCount": cycle_count,
                "sourcePosition": source_position,
                "targetPosition": target_position,
                "link": delivery.to_payload(),
            }),
        );
        if !delivered {
            Self::push_event(
                state,
                "communication.delivery_failed",
                simid,
                json!({
                    "source": source,
                    "sourceAgentId": source_agent_id,
                    "targetAgentId": target_agent_id,
                    "observedAgentId": observed_agent_id,
                    "reason": reason,
                    "cycleCount": cycle_count,
                }),
            );
        }
        delivered
    }

    fn apply_doctrine_runtime_action(
        state: &mut SimulationState,
        simid: Option<String>,
        agent_id: &str,
        invocation: &DoctrineActionInvocation,
        metadata: Value,
    ) {
        let parameter = gaeactor_core::PoiCommandParameter {
            axn_keyword: invocation.action_keyword.clone(),
            axn_vars: vec![invocation.input_var.to_string()],
        };
        Self::apply_action_parameter_locked(
            state,
            simid,
            "doctrine_event",
            agent_id,
            parameter,
            metadata,
        );
    }

    fn register_engagement(
        state: &mut SimulationState,
        simid: Option<String>,
        controller_agent_id: &str,
        effector_agent_id: &str,
        target_agent_id: &str,
        cycle_count: u64,
    ) {
        let key = engagement_key(controller_agent_id, effector_agent_id, target_agent_id);
        let blocked = is_link_blocked(state, effector_agent_id);
        let should_fail = {
            let engagement =
                state
                    .engagement_states
                    .entry(key)
                    .or_insert_with(|| EngagementState {
                        controller_agent_id: controller_agent_id.to_string(),
                        effector_agent_id: effector_agent_id.to_string(),
                        target_agent_id: target_agent_id.to_string(),
                        completed: false,
                        failed: false,
                    });
            if blocked && !engagement.failed && !engagement.completed {
                engagement.failed = true;
                engagement.completed = true;
                true
            } else {
                false
            }
        };
        Self::push_event(
            state,
            "engagement.created",
            simid.clone(),
            json!({
                "controllerAgentId": controller_agent_id,
                "effectorAgentId": effector_agent_id,
                "targetAgentId": target_agent_id,
                "cycleCount": cycle_count,
            }),
        );
        if should_fail {
            Self::push_event(
                state,
                "engagement.intercept_failed",
                simid,
                json!({
                    "controllerAgentId": controller_agent_id,
                    "effectorAgentId": effector_agent_id,
                    "targetAgentId": target_agent_id,
                    "reason": "communication_link_suppressed",
                    "cycleCount": cycle_count,
                }),
            );
        }
    }

    fn register_link_effect(
        state: &mut SimulationState,
        simid: Option<String>,
        source_agent_id: &str,
        relay_agent_id: &str,
        target_agent_id: &str,
        cycle_count: u64,
    ) {
        let effect = LinkEffectState {
            source_agent_id: source_agent_id.to_string(),
            relay_agent_id: relay_agent_id.to_string(),
            target_agent_id: target_agent_id.to_string(),
            effect_kind: "communication_suppression".to_string(),
        };
        let created = state.link_effects.insert(effect);
        Self::push_event(
            state,
            "communication.link_suppressed",
            simid.clone(),
            json!({
                "sourceAgentId": source_agent_id,
                "relayAgentId": relay_agent_id,
                "targetAgentId": target_agent_id,
                "created": created,
                "cycleCount": cycle_count,
            }),
        );

        let failed_keys = state
            .engagement_states
            .iter_mut()
            .filter_map(|(key, engagement)| {
                if engagement.effector_agent_id == target_agent_id
                    && !engagement.completed
                    && !engagement.failed
                {
                    engagement.completed = true;
                    engagement.failed = true;
                    Some(key.clone())
                } else {
                    None
                }
            })
            .collect::<Vec<_>>();
        for key in failed_keys {
            if let Some(engagement) = state.engagement_states.get(&key).cloned() {
                Self::push_event(
                    state,
                    "engagement.intercept_failed",
                    simid.clone(),
                    json!({
                        "controllerAgentId": engagement.controller_agent_id,
                        "effectorAgentId": engagement.effector_agent_id,
                        "targetAgentId": engagement.target_agent_id,
                        "reason": "communication_link_suppressed",
                        "cycleCount": cycle_count,
                    }),
                );
            }
        }
    }

    fn complete_engagement_if_applicable(
        state: &mut SimulationState,
        simid: Option<String>,
        observer_agent_id: &str,
        observed_agent_id: &str,
        cycle_count: u64,
        source_position: &Value,
        target_position: &Value,
    ) {
        let blocked = is_link_blocked(state, observer_agent_id);
        let completed_keys = state
            .engagement_states
            .iter_mut()
            .filter_map(|(key, engagement)| {
                if engagement.effector_agent_id == observer_agent_id
                    && engagement.target_agent_id == observed_agent_id
                    && !engagement.completed
                {
                    engagement.completed = true;
                    if blocked {
                        engagement.failed = true;
                    }
                    Some((key.clone(), engagement.failed))
                } else {
                    None
                }
            })
            .collect::<Vec<_>>();

        for (key, failed) in completed_keys {
            if let Some(engagement) = state.engagement_states.get(&key).cloned() {
                let event_type = if failed {
                    "engagement.intercept_failed"
                } else {
                    "engagement.intercept_succeeded"
                };
                let reason = if failed {
                    "communication_link_suppressed"
                } else {
                    "target_acquired_by_effector"
                };
                Self::push_event(
                    state,
                    event_type,
                    simid.clone(),
                    json!({
                        "controllerAgentId": engagement.controller_agent_id,
                        "effectorAgentId": engagement.effector_agent_id,
                        "targetAgentId": engagement.target_agent_id,
                        "reason": reason,
                        "cycleCount": cycle_count,
                        "sourcePosition": source_position,
                        "targetPosition": target_position,
                    }),
                );
            }
        }
    }
}

fn spatial_source_position(
    state: &SimulationState,
    spatial_event: &crate::spatial::SpatialEvent,
) -> Value {
    let position = spatial_event
        .observation
        .as_ref()
        .map(|observation| (observation.entity_lng, observation.entity_lat))
        .or_else(|| {
            state
                .spatial_index
                .entity_position(&spatial_event.entity_id)
        })
        .or_else(|| {
            spatial_event
                .previous_observation
                .as_ref()
                .map(|observation| (observation.entity_lng, observation.entity_lat))
        });

    position
        .map(|(lon, lat)| {
            let hgt = state
                .runtime_entity_catalog
                .entities
                .iter()
                .find(|entity| entity.entity_id == spatial_event.entity_id)
                .and_then(|entity| {
                    extract_f64(&entity.payload, &["rtHgt", "hgt", "height", "altitude"])
                });

            json!({
                "lon": lon,
                "lat": lat,
                "hgt": hgt,
            })
        })
        .unwrap_or(Value::Null)
}

fn spatial_sensor_position(
    state: &SimulationState,
    spatial_event: &crate::spatial::SpatialEvent,
) -> Value {
    let position = spatial_event
        .observation
        .as_ref()
        .map(|observation| (observation.sensor_lng, observation.sensor_lat))
        .or_else(|| {
            state
                .spatial_index
                .sensor_position(&spatial_event.sensor_id)
        })
        .or_else(|| {
            spatial_event
                .previous_observation
                .as_ref()
                .map(|observation| (observation.sensor_lng, observation.sensor_lat))
        });

    position
        .map(|(lon, lat)| {
            json!({
                "lon": lon,
                "lat": lat,
            })
        })
        .unwrap_or(Value::Null)
}

fn spatial_previous_source_position(spatial_event: &crate::spatial::SpatialEvent) -> Value {
    spatial_event
        .previous_observation
        .as_ref()
        .map(|observation| {
            json!({
                "lon": observation.entity_lng,
                "lat": observation.entity_lat,
            })
        })
        .unwrap_or(Value::Null)
}

fn spatial_observation_payload(observation: Option<&crate::spatial::SpatialObservation>) -> Value {
    observation
        .map(|observation| {
            json!({
                "entityPosition": {
                    "lon": observation.entity_lng,
                    "lat": observation.entity_lat,
                },
                "sensorPosition": {
                    "lon": observation.sensor_lng,
                    "lat": observation.sensor_lat,
                },
                "rangeKm": observation.range_km,
                "bearingDeg": observation.bearing_deg,
                "signal": observation.signal.as_ref().map(|signal| json!({
                    "usage": signal.usage,
                    "frequencyHz": signal.frequency_hz,
                    "txPowerWatts": signal.tx_power_watts,
                    "pathLossDb": signal.path_loss_db,
                    "receivedPowerWatts": signal.received_power_watts,
                    "minReceivedPowerWatts": signal.min_received_power_watts,
                    "propagatorModel": signal.propagator_model,
                    "suppressed": signal.suppressed,
                    "jamToSignalDb": signal.jam_to_signal_db,
                })),
            })
        })
        .unwrap_or(Value::Null)
}

fn reset_runtime_transients(state: &mut SimulationState) {
    state.spatial_index = Default::default();
    state.communication_index = Default::default();
    state.smd_effects.clear();
    state.engagement_states.clear();
    state.link_effects.clear();
    state.launched_entities.clear();
}

fn doctrine_action_waits_for_runtime_context(invocation: &DoctrineActionInvocation) -> bool {
    if invocation.subject.as_deref() == Some("$$SelectedAgentId") {
        return true;
    }
    if invocation.action_keyword == "TargetAllocFollow" {
        return true;
    }
    invocation
        .raw_input_var
        .as_deref()
        .is_some_and(|raw| raw.contains("$$Target") || raw.contains("$$Selected"))
}

fn doctrine_action_defer_reason(invocation: &DoctrineActionInvocation) -> &'static str {
    if invocation.subject.as_deref() == Some("$$SelectedAgentId") {
        "pending_selector_resolution"
    } else {
        "pending_runtime_context"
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

fn resolve_descendant_with_action(
    state: &SimulationState,
    owner_agent_id: &str,
    action_keyword: &str,
) -> Option<String> {
    state
        .runtime_entity_catalog
        .entities
        .iter()
        .filter(|entity| entity.entity_id != owner_agent_id)
        .filter(|entity| is_descendant_of(state, owner_agent_id, &entity.entity_id))
        .find(|entity| agent_supports_action(state, &entity.entity_id, action_keyword))
        .map(|entity| entity.entity_id.clone())
}

fn resolve_support_agent_with_action(
    state: &SimulationState,
    observer_agent_id: &str,
    observed_agent_id: &str,
    action_keywords: &[&str],
) -> Option<String> {
    state
        .runtime_entity_catalog
        .entities
        .iter()
        .filter(|entity| {
            entity.entity_id != observer_agent_id
                && entity.entity_id != observed_agent_id
                && !are_assembled_related(state, observer_agent_id, &entity.entity_id)
        })
        .filter(|entity| {
            action_keywords
                .iter()
                .any(|keyword| agent_supports_action(state, &entity.entity_id, keyword))
        })
        .max_by_key(|entity| {
            action_keywords
                .iter()
                .filter(|keyword| agent_supports_action(state, &entity.entity_id, keyword))
                .count()
        })
        .map(|entity| entity.entity_id.clone())
}

fn agent_supports_action(state: &SimulationState, agent_id: &str, action_keyword: &str) -> bool {
    state
        .runtime_action_catalog
        .get(agent_id)
        .is_some_and(|catalog| catalog.contains_key(action_keyword))
}

fn is_runtime_entity_deployed(state: &SimulationState, agent_id: &str) -> bool {
    if state.launched_entities.contains(agent_id) {
        return true;
    }
    match runtime_path(state, agent_id) {
        Some(path) => !path.contains('/'),
        None => true,
    }
}

fn is_runtime_entity_mounted(state: &SimulationState, agent_id: &str) -> bool {
    agent_supports_action(state, agent_id, "Launch") && !is_runtime_entity_deployed(state, agent_id)
}

fn runtime_parent_id(state: &SimulationState, agent_id: &str) -> Option<String> {
    let path = runtime_path(state, agent_id)?;
    let (parent_path, _) = path.rsplit_once('/')?;

    state
        .runtime_entity_catalog
        .entities
        .iter()
        .find(|entity| runtime_path(state, &entity.entity_id).as_deref() == Some(parent_path))
        .map(|entity| entity.entity_id.clone())
        .or_else(|| {
            parent_path
                .rsplit('/')
                .next()
                .filter(|value| !value.is_empty())
                .map(ToOwned::to_owned)
        })
}

fn sync_mounted_child_entities(state: &mut SimulationState, cycle_count: u64, timestamp_ms: i64) {
    let mounted_children = state
        .runtime_entity_catalog
        .entities
        .iter()
        .filter(|entity| is_runtime_entity_mounted(state, &entity.entity_id))
        .filter_map(|entity| {
            let parent_id = runtime_parent_id(state, &entity.entity_id)?;
            let parent_payload = state
                .runtime_entity_catalog
                .entities
                .iter()
                .find(|candidate| candidate.entity_id == parent_id)
                .map(|candidate| candidate.payload.clone())?;
            Some((entity.entity_id.clone(), parent_id, parent_payload))
        })
        .collect::<Vec<_>>();

    for (child_id, parent_id, parent_payload) in mounted_children {
        let position = extract_vec3(&parent_payload, "position_meters").or_else(|| {
            let lon = extract_f64(&parent_payload, &["rtLon", "lon", "lng", "longitude"])?;
            let lat = extract_f64(&parent_payload, &["rtLat", "lat", "latitude"])?;
            let hgt = extract_f64(&parent_payload, &["rtHgt", "hgt", "altitude"]).unwrap_or(0.0);
            Some([lon, lat, hgt])
        });
        let Some(position) = position else {
            continue;
        };
        let attitude = extract_vec3(&parent_payload, "attitude_deg").unwrap_or_else(|| {
            [
                0.0,
                0.0,
                extract_f64(&parent_payload, &["azimuth", "headingDeg", "heading"]).unwrap_or(0.0),
            ]
        });

        let Some(entity) = state
            .runtime_entity_catalog
            .entities
            .iter_mut()
            .find(|entity| entity.entity_id == child_id)
        else {
            continue;
        };
        entity.payload["mounted"] = json!(true);
        entity.payload["mountedToAgentId"] = json!(parent_id);
        entity.payload["releasedFromParent"] = json!(false);
        entity.payload["position_meters"] = json!(position);
        entity.payload["velocity_mps"] = json!([0.0, 0.0, 0.0]);
        entity.payload["attitude_deg"] = json!(attitude);
        entity.payload["rtLon"] = json!(position[0]);
        entity.payload["rtLat"] = json!(position[1]);
        entity.payload["rtHgt"] = json!(position[2]);
        entity.payload["runtimeCycleCount"] = json!(cycle_count);
        entity.payload["lastMotionTimestampMs"] = json!(timestamp_ms);
        entity.payload["scalar_speed_mps"] = json!(0.0);
    }
}

fn is_hostile_observation(
    state: &SimulationState,
    observer_agent_id: &str,
    target_agent_id: &str,
) -> bool {
    let Some(observer_affiliation) = agent_affiliation(state, observer_agent_id) else {
        return true;
    };
    let Some(target_affiliation) = agent_affiliation(state, target_agent_id) else {
        return true;
    };
    observer_affiliation != target_affiliation
}

fn agent_affiliation(state: &SimulationState, agent_id: &str) -> Option<String> {
    let runtime_entity = state
        .runtime_entity_catalog
        .entities
        .iter()
        .find(|entity| entity.entity_id == agent_id)?;
    extract_string(
        &runtime_entity.payload,
        &["agentCamp", "camp", "force", "faction", "team", "iffcode"],
    )
    .or_else(|| {
        state
            .entity_catalog
            .entities
            .iter()
            .find(|entity| entity.entity_kind == runtime_entity.entity_kind)
            .and_then(|entity| {
                extract_string(
                    &entity.payload,
                    &["agentCamp", "camp", "force", "faction", "team", "iffcode"],
                )
            })
    })
    .filter(|value| !value.is_empty())
}

fn are_assembled_related(state: &SimulationState, left_id: &str, right_id: &str) -> bool {
    is_descendant_of(state, left_id, right_id) || is_descendant_of(state, right_id, left_id)
}

fn is_descendant_of(state: &SimulationState, ancestor_id: &str, candidate_id: &str) -> bool {
    let Some(ancestor_path) = runtime_path(state, ancestor_id) else {
        return false;
    };
    let Some(candidate_path) = runtime_path(state, candidate_id) else {
        return false;
    };
    candidate_path.starts_with(&format!("{ancestor_path}/"))
}

fn runtime_path(state: &SimulationState, agent_id: &str) -> Option<String> {
    state
        .runtime_entity_catalog
        .entities
        .iter()
        .find(|entity| entity.entity_id == agent_id)
        .and_then(|entity| extract_string(&entity.payload, &["asmParentPath"]))
        .or_else(|| Some(agent_id.to_string()))
}

fn engagement_key(
    controller_agent_id: &str,
    effector_agent_id: &str,
    target_agent_id: &str,
) -> String {
    format!("{controller_agent_id}::{effector_agent_id}::{target_agent_id}")
}

fn is_link_blocked(state: &SimulationState, target_agent_id: &str) -> bool {
    state
        .link_effects
        .iter()
        .any(|effect| effect.target_agent_id == target_agent_id)
}

fn blocked_communication_agents(state: &SimulationState) -> BTreeSet<String> {
    state
        .link_effects
        .iter()
        .map(|effect| effect.target_agent_id.clone())
        .collect()
}

fn parse_formations_payload(payload: &Value) -> Vec<FormationSnapshot> {
    let items = payload
        .get("formations")
        .and_then(Value::as_array)
        .or_else(|| payload.as_array())
        .cloned()
        .unwrap_or_default();

    items
        .into_iter()
        .enumerate()
        .filter_map(|(index, item)| parse_formation_item(&item, index))
        .collect()
}

fn count_doctrines(payload: &Value) -> usize {
    doctrine_items(payload).len()
}

fn parse_doctrine_launch_events(payload: &Value) -> Vec<Value> {
    let mut launches = Vec::new();

    for doctrine in doctrine_items(payload) {
        let doctrine_sig = extract_string(
            &doctrine,
            &["doctSignature", "doctrineSig", "signature", "id"],
        );
        let doctrine_keyword =
            extract_string(&doctrine, &["doctKeyword", "doctrineKeyword", "keyword"]);
        let doctrine_name = extract_string(&doctrine, &["doctNameI18n", "doctName", "name"]);
        let owner_id = extract_string(&doctrine, &["doctOwnerAgentId", "ownerAgentId", "agentId"]);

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
                let action_keyword = extract_string(action, &["keyword", "axnKeyword", "action"]);
                if action_keyword.as_deref() != Some("Launch") {
                    continue;
                }

                let subject =
                    extract_string(action, &["subject"]).unwrap_or_else(|| "$$Self".to_string());
                let launcher_id = resolve_launch_agent_id(owner_id.as_deref(), &subject);
                let input_var = extract_string(action, &["inputVar"])
                    .and_then(|raw| serde_json::from_str::<Value>(&raw).ok())
                    .unwrap_or(Value::Null);
                let launch_route_keyword = extract_launch_route_keyword(&input_var);
                let launcher_id_alias = launcher_id.clone();

                launches.push(json!({
                    "agentId": launcher_id,
                    "launcherId": launcher_id_alias,
                    "subject": subject,
                    "actionKeyword": action_keyword,
                    "doctrineSig": doctrine_sig,
                    "doctrineKeyword": doctrine_keyword,
                    "doctrineName": doctrine_name,
                    "timeOffset": extract_i32(action, &["timeOffset"]).unwrap_or_default(),
                    "launchRouteKeyword": launch_route_keyword,
                    "inputVar": input_var,
                }));
            }
        }
    }

    launches
}

fn doctrine_items(payload: &Value) -> Vec<Value> {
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

fn resolve_launch_agent_id(owner_id: Option<&str>, subject: &str) -> Option<String> {
    if subject.is_empty() || subject == "$$Self" {
        owner_id.map(ToString::to_string)
    } else if subject.starts_with("$$") {
        owner_id.map(ToString::to_string)
    } else {
        Some(subject.to_string())
    }
}

fn extract_launch_route_keyword(input_var: &Value) -> Option<String> {
    input_var.as_object().and_then(|object| {
        object.iter().find_map(|(key, value)| {
            if !key.starts_with("LaunchWpk") {
                return None;
            }
            match value {
                Value::String(text) => Some(text.clone()),
                Value::Number(number) => Some(number.to_string()),
                _ => None,
            }
        })
    })
}

fn parse_formation_item(value: &Value, index: usize) -> Option<FormationSnapshot> {
    let formation_sig = extract_string(
        value,
        &["formationSig", "formationSIG", "sig", "formationId"],
    )
    .unwrap_or_else(|| format!("formation-{index}"));

    Some(FormationSnapshot {
        formation_sig,
        formation_code: extract_string(value, &["formationCode", "code"]).unwrap_or_default(),
        formation_name: extract_string(value, &["formationName", "name"]).unwrap_or_default(),
        formation_name_i18n: extract_string(value, &["formationNameI18n", "nameI18n"])
            .unwrap_or_default(),
        formation_pattern: extract_i32(value, &["formationPattern", "pattern"]).unwrap_or_default(),
        formation_pattern_params: extract_string(
            value,
            &["formationPatternParams", "patternParams"],
        )
        .unwrap_or_default(),
        formation_members: value
            .get("formationMembers")
            .and_then(Value::as_array)
            .into_iter()
            .flatten()
            .enumerate()
            .map(|(member_index, member)| FormationMemberSnapshot {
                agent_id: extract_string(
                    member,
                    &["agentId", "agentid", "agentInstId", "entitySignature"],
                )
                .unwrap_or_else(|| format!("formation-agent-{member_index}")),
                agent_offsetx: extract_f64(member, &["agentOffsetx", "offsetx"])
                    .unwrap_or_default(),
                agent_offsety: extract_f64(member, &["agentOffsety", "offsety"])
                    .unwrap_or_default(),
                agent_offsetz: extract_f64(member, &["agentOffsetz", "offsetz"])
                    .unwrap_or_default(),
                is_main_root: member
                    .get("isMainRoot")
                    .and_then(Value::as_bool)
                    .unwrap_or(member_index == 0),
                member_level_path: extract_string(
                    member,
                    &["memberLevelPath", "levelPath", "asmParentPath"],
                )
                .unwrap_or_default(),
                member_index: extract_i32(member, &["memberIndex", "index"])
                    .unwrap_or(member_index as i32),
            })
            .collect(),
    })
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

fn extract_i32(value: &Value, keys: &[&str]) -> Option<i32> {
    keys.iter().find_map(|key| {
        value.get(*key).and_then(|item| match item {
            Value::Number(number) => number.as_i64().and_then(|raw| i32::try_from(raw).ok()),
            Value::String(text) => text.parse::<i32>().ok(),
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

fn tick_interval_ms_for_speed(_speed: f64) -> u64 {
    100
}

fn tick_delta_seconds(interval_ms: u64, runtime_speed: f64) -> f64 {
    (interval_ms as f64 / 1000.0) * runtime_speed.max(0.1)
}

fn extract_waypoints(payload: &Value) -> Option<Vec<Value>> {
    payload
        .get("waypoints")
        .and_then(Value::as_array)
        .map(|items| items.to_vec())
}

fn apply_runtime_kinematics(
    state: &mut SimulationState,
    entity_id: &str,
    kinematics: &EntityKinematics,
    cycle_count: u64,
    timestamp_ms: i64,
) {
    let Some(entity) = state
        .runtime_entity_catalog
        .entities
        .iter_mut()
        .find(|entity| entity.entity_id == entity_id)
    else {
        return;
    };

    entity.payload["position_meters"] = json!(kinematics.position_meters);
    entity.payload["velocity_mps"] = json!(kinematics.velocity_mps);
    entity.payload["attitude_deg"] = json!(kinematics.attitude_deg);
    entity.payload["rtLon"] = json!(kinematics.position_meters[0]);
    entity.payload["rtLat"] = json!(kinematics.position_meters[1]);
    entity.payload["rtHgt"] = json!(kinematics.position_meters[2]);
    entity.payload["runtimeCycleCount"] = json!(cycle_count);
    entity.payload["lastMotionTimestampMs"] = json!(timestamp_ms);
    if let Some(speed) = kinematics.scalar_speed_mps {
        entity.payload["scalar_speed_mps"] = json!(speed);
    }
}

fn sync_spatial_index(state: &mut SimulationState) {
    state.spatial_index.clear_entities();
    state.spatial_index.clear_sensors();

    for entity in &state.runtime_entity_catalog.entities {
        if agent_supports_action(state, &entity.entity_id, "Launch")
            && !is_runtime_entity_deployed(state, &entity.entity_id)
        {
            continue;
        }
        let Some(lng) = extract_f64(&entity.payload, &["rtLon", "lon", "lng", "longitude"]) else {
            continue;
        };
        let Some(lat) = extract_f64(&entity.payload, &["rtLat", "lat", "latitude"]) else {
            continue;
        };
        state
            .spatial_index
            .update_entity(&entity.entity_id, lng, lat);

        let registrations = extract_sensor_registrations(entity, lng, lat);
        if registrations.is_empty() {
            continue;
        }

        for registration in registrations {
            state
                .spatial_index
                .register_sensor_with_config(registration);
        }
    }
}

fn sync_communication_index(state: &mut SimulationState) {
    state.communication_index.clear();

    for entity in &state.runtime_entity_catalog.entities {
        let Some(lng) = extract_f64(&entity.payload, &["rtLon", "lon", "lng", "longitude"]) else {
            continue;
        };
        let Some(lat) = extract_f64(&entity.payload, &["rtLat", "lat", "latitude"]) else {
            continue;
        };
        for endpoint in
            communication_endpoints_from_payload(&entity.entity_id, &entity.payload, lng, lat)
        {
            state.communication_index.register_endpoint(endpoint);
        }
    }
}

fn extract_sensor_registrations(
    entity: &EntityRecord,
    lng: f64,
    lat: f64,
) -> Vec<SensorRegistration> {
    let mut registrations = Vec::new();

    if let Some(media) = entity
        .payload
        .get("sensingMedias")
        .and_then(Value::as_array)
    {
        registrations.extend(media.iter().filter_map(|item| {
            sensor_registration_from_payload(&entity.entity_id, item, lng, lat)
        }));
    }

    if let Some(fields) = entity.payload.get("fldmds").and_then(Value::as_array) {
        for field in fields {
            if let Some(medias) = field.get("smds").and_then(Value::as_array) {
                registrations.extend(medias.iter().filter_map(|item| {
                    sensor_registration_from_payload(&entity.entity_id, item, lng, lat)
                }));
            }
        }
    }

    registrations
}

fn sensor_registration_from_payload(
    owner_entity_id: &str,
    item: &Value,
    lng: f64,
    lat: f64,
) -> Option<SensorRegistration> {
    let sensor_id = extract_string(item, &["sensorId", "sensingMediaId", "fldid", "fieldId"])?;
    let radius_m = extract_f64(item, &["radius_m", "radius", "sensorRadiusM"])?;
    if radius_m <= 0.0 {
        return None;
    }

    let frequency = scaled_frequency_hz(
        extract_f64(item, &["frqmean", "frequencyHz", "freqHz"]).unwrap_or(1.0e9),
        extract_i32(item, &["wavescale", "frqscale", "frequencyScale"]).unwrap_or(0),
    );
    let bandwidth = scaled_frequency_hz(
        extract_f64(item, &["frqvarn", "bandwidthHz", "freqVarHz"]).unwrap_or(0.0),
        extract_i32(item, &["wavescale", "frqscale", "frequencyScale"]).unwrap_or(0),
    );
    let usage = extract_i32(item, &["frqusage", "usage"])
        .and_then(|value| u8::try_from(value).ok())
        .unwrap_or(WAVE_USAGE_DETECTION);

    Some(SensorRegistration {
        id: sensor_id,
        owner_entity_id: owner_entity_id.to_string(),
        center_lng: lng,
        center_lat: lat,
        radius_km: radius_m / 1000.0,
        usage,
        frequency_hz: frequency,
        bandwidth_hz: bandwidth,
        tx_power_watts: extract_f64(item, &["pwr_watts", "txPowerWatts", "powerWatts"])
            .unwrap_or_default(),
        min_received_power_watts: extract_f64(
            item,
            &[
                "min_received_power_watts",
                "minReceivedPowerWatts",
                "rxThresholdWatts",
            ],
        )
        .unwrap_or(1.0e-30),
        propagator_model: extract_i32(item, &["ppgt_mdl", "propagatorModel"])
            .and_then(|value| u32::try_from(value).ok())
            .unwrap_or(PROPAGATOR_FSPPGTL_P2P),
        rcs_square_meters: extract_f64(item, &["rcs", "rcsSquareMeters"]).unwrap_or(1.0),
        full_scan: false,
    })
}

fn scaled_frequency_hz(value: f64, scale: i32) -> f64 {
    if !value.is_finite() {
        return 1.0e-10;
    }
    let multiplier = match scale {
        1 => 1.0e3,
        2 => 1.0e6,
        3 => 1.0e9,
        4 => 1.0e12,
        5 => 1.0e15,
        _ => 1.0,
    };
    (value * multiplier).max(1.0e-10)
}
