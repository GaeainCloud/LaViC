use gaeactor_core::{
    AgentBatch, AgentSeed, ExperimentCommand, ExperimentDataCommand, HandleAgentAssignment,
    PoiCommand, PoiCommandParameter, ProgressCommand, ReviewControlCommand, ReviewLoadCommand,
    RuntimePatternAgentCommand, RuntimePatternCommand, RuntimeTimelineCommand, ScriptUpdateCommand,
};
use gaeactor_model_sdk::PluginKind;
use gaeactor_transmit::TransmissionChannel;
use serde_json::json;

use super::{AgentDtSnapshot, FormationAgentsChangeSnapshot, SharedSimulationRuntime};

#[test]
fn runtime_pattern_populates_runtime_entity_and_timeline_catalogs() {
    let runtime = SharedSimulationRuntime::new();

    let state = runtime.ingest_runtime_pattern(RuntimePatternCommand {
        pattern_sig: "pattern-alpha".to_string(),
        pattern_name: Some("alpha".to_string()),
        pattern_name_i18n: None,
        pattern_note: None,
        pattern_agents: vec![
            RuntimePatternAgentCommand {
                agent_id: "runtime-agent-1".to_string(),
                agent_inst_id: Some("inst-1".to_string()),
                agent_entity_id: Some("entity-1".to_string()),
                agent_key: Some("ship".to_string()),
                instance_name: Some("ship-1".to_string()),
                agent_label: None,
                asm_parent_path: None,
                azimuth: Some(90.0),
                speed0: Some(12.0),
                iffcode: Some("001".to_string()),
                cluster_codes: vec!["blue".to_string()],
                waypoints_index_active: Some(0),
                ncycles: Some(1),
                waypoints_count: 2,
                payload: json!({"agentId": "runtime-agent-1"}),
            },
            RuntimePatternAgentCommand {
                agent_id: "runtime-agent-2".to_string(),
                agent_inst_id: Some("inst-2".to_string()),
                agent_entity_id: Some("entity-2".to_string()),
                agent_key: Some("uav".to_string()),
                instance_name: Some("uav-1".to_string()),
                agent_label: None,
                asm_parent_path: None,
                azimuth: Some(45.0),
                speed0: Some(30.0),
                iffcode: Some("001".to_string()),
                cluster_codes: vec!["blue".to_string()],
                waypoints_index_active: Some(0),
                ncycles: Some(2),
                waypoints_count: 3,
                payload: json!({"agentId": "runtime-agent-2"}),
            },
        ],
        timelines: vec![RuntimeTimelineCommand {
            time_event_agent_id: "timeline-agent-1".to_string(),
            time_event_agent_info: Some(json!({"carrier": "runtime-agent-1"})),
            time_event_count: 2,
            payload: json!({"timeEventAgentId": "timeline-agent-1"}),
        }],
        audit: None,
    });

    assert_eq!(state.agent_runtime_id, "pattern-alpha");
    assert_eq!(state.agents_id.len(), 2);

    let inner = runtime.inner.read().expect("simulation state poisoned");
    assert_eq!(inner.runtime_pattern_catalog.len(), 1);
    assert_eq!(inner.runtime_entity_catalog.count(), 2);
    assert_eq!(inner.timeline_catalog.len(), 1);
    assert_eq!(inner.runtime_entity_catalog.by_kind()["ship"], 1);
    assert_eq!(
        inner
            .timeline_catalog
            .get("timeline-agent-1")
            .and_then(|timeline| timeline.time_event_agent_info.clone())
            .expect("timeline agent info should exist")["carrier"],
        "runtime-agent-1"
    );
}

#[test]
fn reingesting_same_pattern_rebuilds_runtime_catalogs_instead_of_appending_stale_entries() {
    let runtime = SharedSimulationRuntime::new();

    runtime.ingest_runtime_pattern(RuntimePatternCommand {
        pattern_sig: "pattern-alpha".to_string(),
        pattern_name: None,
        pattern_name_i18n: None,
        pattern_note: None,
        pattern_agents: vec![RuntimePatternAgentCommand {
            agent_id: "runtime-agent-1".to_string(),
            agent_inst_id: None,
            agent_entity_id: None,
            agent_key: Some("ship".to_string()),
            instance_name: None,
            agent_label: None,
            asm_parent_path: None,
            azimuth: None,
            speed0: None,
            iffcode: None,
            cluster_codes: Vec::new(),
            waypoints_index_active: None,
            ncycles: None,
            waypoints_count: 0,
            payload: json!({"agentId": "runtime-agent-1"}),
        }],
        timelines: vec![RuntimeTimelineCommand {
            time_event_agent_id: "timeline-agent-1".to_string(),
            time_event_agent_info: None,
            time_event_count: 1,
            payload: json!({"timeEventAgentId": "timeline-agent-1"}),
        }],
        audit: None,
    });

    runtime.ingest_runtime_pattern(RuntimePatternCommand {
        pattern_sig: "pattern-alpha".to_string(),
        pattern_name: None,
        pattern_name_i18n: None,
        pattern_note: None,
        pattern_agents: vec![RuntimePatternAgentCommand {
            agent_id: "runtime-agent-2".to_string(),
            agent_inst_id: None,
            agent_entity_id: None,
            agent_key: Some("uav".to_string()),
            instance_name: None,
            agent_label: None,
            asm_parent_path: None,
            azimuth: None,
            speed0: None,
            iffcode: None,
            cluster_codes: Vec::new(),
            waypoints_index_active: None,
            ncycles: None,
            waypoints_count: 0,
            payload: json!({"agentId": "runtime-agent-2"}),
        }],
        timelines: vec![RuntimeTimelineCommand {
            time_event_agent_id: "timeline-agent-2".to_string(),
            time_event_agent_info: None,
            time_event_count: 1,
            payload: json!({"timeEventAgentId": "timeline-agent-2"}),
        }],
        audit: None,
    });

    let inner = runtime.inner.read().expect("simulation state poisoned");
    assert_eq!(inner.runtime_pattern_catalog.len(), 1);
    assert_eq!(inner.runtime_entity_catalog.count(), 1);
    assert_eq!(
        inner.runtime_entity_catalog.ids(),
        vec!["runtime-agent-2".to_string()]
    );
    assert_eq!(
        inner.timeline_catalog.keys().cloned().collect::<Vec<_>>(),
        vec!["timeline-agent-2".to_string()]
    );
}

#[test]
fn ingesting_design_agents_extracts_plugin_templates_and_runtime_bindings() {
    let runtime = SharedSimulationRuntime::new();

    runtime.ingest_agents(AgentBatch {
        agents: vec![
            AgentSeed {
                entity_id: "design-ship".to_string(),
                entity_kind: "ShipSimple".to_string(),
                payload: json!({
                    "missionableDynamics": [{
                        "dynAsDefault": true,
                        "dynKeyword": "SimpleShip",
                        "dynPluginName": "iagnt_dynamics_ship_simple",
                        "dynSettings": {
                            "V_max": 15.0,
                            "port_speed": 8.0,
                            "port_azimuth": 45.0,
                            "modeSettings": [{
                                "modeIndex": 0,
                                "modeName": "SailOut",
                                "modeKeyword": "SailOut",
                                "modeParamType": "Location"
                            }]
                        }
                    }],
                    "axns": [{
                        "scriptId": "action-ship-sail-out",
                        "axnKeyword": "ship_simple_sail_out",
                        "axnNameI18n": "sail_out",
                        "axnActivated": true,
                        "vardefs": [{
                            "varKeyword": "target_speed",
                            "varDefault": ["8.0"]
                        }],
                        "axnScript": [
                            "dyn_set_mode(Agent, \"SimpleShip\", 0, Numbers([target_speed]), true);"
                        ]
                    }],
                    "rSchedulers": [],
                    "vardefs": [],
                    "waypoints": [],
                }),
            },
            AgentSeed {
                entity_id: "".to_string(),
                entity_kind: "OtherTemplate".to_string(),
                payload: json!({
                    "agentName": "empty-id-template",
                    "missionableDynamics": [],
                    "axns": [],
                    "fldmds": [{
                        "fldmdName": "should-not-merge",
                        "smds": []
                    }]
                }),
            },
        ],
    });

    runtime.ingest_runtime_pattern(RuntimePatternCommand {
        pattern_sig: "pattern-alpha".to_string(),
        pattern_name: None,
        pattern_name_i18n: None,
        pattern_note: None,
        pattern_agents: vec![RuntimePatternAgentCommand {
            agent_id: "runtime-ship-1".to_string(),
            agent_inst_id: None,
            agent_entity_id: Some("".to_string()),
            agent_key: Some("ShipSimple".to_string()),
            instance_name: None,
            agent_label: None,
            asm_parent_path: None,
            azimuth: Some(0.0),
            speed0: Some(0.0),
            iffcode: None,
            cluster_codes: Vec::new(),
            waypoints_index_active: None,
            ncycles: None,
            waypoints_count: 0,
            payload: json!({"agentId": "runtime-ship-1"}),
        }],
        timelines: Vec::new(),
        audit: None,
    });

    let inner = runtime.inner.read().expect("simulation state poisoned");
    let plugin_template = inner
        .design_plugin_catalog
        .get("ShipSimple")
        .expect("plugin template should exist");
    assert_eq!(plugin_template.binding_count(), 2);
    assert_eq!(plugin_template.by_kind()[&PluginKind::Dynamics], 1);
    assert_eq!(plugin_template.by_kind()[&PluginKind::RuntimeScheduler], 1);
    assert_eq!(
        inner
            .design_action_catalog
            .get("ShipSimple")
            .expect("action template should exist")
            .len(),
        1
    );

    let runtime_bindings = inner
        .runtime_plugin_catalog
        .get("runtime-ship-1")
        .expect("runtime bindings should exist");
    let runtime_entity = inner
        .runtime_entity_catalog
        .entities
        .iter()
        .find(|entity| entity.entity_id == "runtime-ship-1")
        .expect("runtime entity should exist");
    assert!(runtime_entity.payload.get("missionableDynamics").is_some());
    assert!(runtime_entity.payload.get("axns").is_some());
    assert!(runtime_entity.payload.get("fldmds").is_none());
    assert_eq!(runtime_entity.payload["agentId"], "runtime-ship-1");
    assert_eq!(runtime_bindings.binding_count(), 2);
    assert!(
        inner
            .runtime_action_catalog
            .get("runtime-ship-1")
            .expect("runtime action templates should exist")
            .contains_key("ship_simple_sail_out")
    );
    assert!(
        inner
            .runtime_plugin_states
            .get("runtime-ship-1")
            .expect("runtime plugin states should exist")
            .keys()
            .any(|key| key.starts_with("iagnt_dynamics_ship_simple::"))
    );
}

#[test]
fn poi_command_dispatches_action_template_into_runtime_plugin_state() {
    let runtime = SharedSimulationRuntime::new();

    runtime.ingest_agents(AgentBatch {
        agents: vec![AgentSeed {
            entity_id: "design-uav".to_string(),
            entity_kind: "UAVCTBR".to_string(),
            payload: json!({
                "missionableDynamics": [{
                    "dynAsDefault": true,
                    "dynKeyword": "UAVCTBR",
                    "dynPluginName": "iagnt_dynamics_uav_ctbr",
                    "dynSettings": {
                        "cruise_speed": 15.0,
                        "max_forward_speed": 22.0,
                        "max_climb_rate": 5.0,
                        "modeSettings": [{
                            "modeIndex": 20,
                            "modeName": "PointFlight",
                            "modeKeyword": "PointFlight",
                            "modeParamType": "DoubleVector"
                        }]
                    }
                }],
                "axns": [{
                    "scriptId": "action-uav-point-flight",
                    "axnKeyword": "uavctbr_point_flight",
                    "axnNameI18n": "point_flight",
                    "axnActivated": true,
                    "vardefs": [
                        { "varKeyword": "point_lon", "varDefault": ["113.2928"] },
                        { "varKeyword": "point_lat", "varDefault": ["23.3874"] },
                        { "varKeyword": "point_hgt", "varDefault": ["35"] }
                    ],
                    "axnScript": [
                        "dyn_set_mode(Agent, \"UAVCTBR\", 20, Numbers([point_lon, point_lat, point_hgt]), true);"
                    ]
                }],
                "rSchedulers": [],
                "vardefs": [],
                "waypoints": [],
            }),
        }],
    });

    runtime.ingest_runtime_pattern(RuntimePatternCommand {
        pattern_sig: "pattern-uav".to_string(),
        pattern_name: None,
        pattern_name_i18n: None,
        pattern_note: None,
        pattern_agents: vec![RuntimePatternAgentCommand {
            agent_id: "runtime-uav-1".to_string(),
            agent_inst_id: None,
            agent_entity_id: None,
            agent_key: Some("UAVCTBR".to_string()),
            instance_name: None,
            agent_label: None,
            asm_parent_path: None,
            azimuth: Some(0.0),
            speed0: Some(0.0),
            iffcode: None,
            cluster_codes: Vec::new(),
            waypoints_index_active: None,
            ncycles: None,
            waypoints_count: 0,
            payload: json!({"agentId": "runtime-uav-1"}),
        }],
        timelines: Vec::new(),
        audit: None,
    });

    let result = runtime.apply_poi_command(PoiCommand {
        record_sig: Some("record-1".to_string()),
        poiname: None,
        poicmd: None,
        pattern_id: Some("pattern-uav".to_string()),
        agent_id: Some("runtime-uav-1".to_string()),
        parameters: vec![PoiCommandParameter {
            axn_keyword: "uavctbr_point_flight".to_string(),
            axn_vars: vec![
                r#"{"point_lon":"120.1"}"#.to_string(),
                r#"{"point_lat":"30.2"}"#.to_string(),
                r#"{"point_hgt":"80"}"#.to_string(),
            ],
        }],
    });

    assert!(result.processed);
    assert_eq!(result.actions_applied, 1);

    let inner = runtime.inner.read().expect("simulation state poisoned");
    let plugin_states = inner
        .runtime_plugin_states
        .get("runtime-uav-1")
        .expect("runtime plugin states should exist");
    let scheduler_state = plugin_states
        .get("iagnt_rscheduler_mode_dispatch::mode-dispatch")
        .expect("scheduler state should exist");
    let dynamics_state = plugin_states
        .get("iagnt_dynamics_uav_ctbr::UAVCTBR")
        .expect("uav dynamics state should exist");

    assert_eq!(scheduler_state["activeModeIndex"], 20);
    assert_eq!(scheduler_state["activeModeKeyword"], "PointFlight");
    assert_eq!(dynamics_state["metadata"]["active_mode_index"], 20);
    assert_eq!(
        dynamics_state["metadata"]["point_flight_target"]["point_lon"],
        120.1
    );
    assert_eq!(
        dynamics_state["metadata"]["point_flight_target"]["point_hgt"],
        80
    );
}

#[test]
fn review_commands_update_review_session_and_replay_frames() {
    let runtime = SharedSimulationRuntime::new();

    runtime.load_review(ReviewLoadCommand {
        reviewdata: "sample-review-data".to_string(),
        operate: "load".to_string(),
    });
    runtime.control_review(ReviewControlCommand {
        ctrltype: "prgctrl".to_string(),
        ctrlparam: "2.5".to_string(),
        simid: Some("sim-review".to_string()),
        record_sig: Some("record-42".to_string()),
    });
    runtime.control_review(ReviewControlCommand {
        ctrltype: "processctrl".to_string(),
        ctrlparam: "play".to_string(),
        simid: Some("sim-review".to_string()),
        record_sig: Some("record-42".to_string()),
    });

    let review_session = runtime.review_session();
    assert!(review_session.loaded);
    assert_eq!(review_session.loaded_review_bytes, 18);
    assert_eq!(review_session.control_count, 2);
    assert_eq!(review_session.record_sig.as_deref(), Some("record-42"));
    assert_eq!(review_session.last_ctrlparam.as_deref(), Some("play"));
    assert_eq!(review_session.playback_state.as_str(), "playing");
    assert_eq!(review_session.playback_speed, 2.5);
    assert_eq!(review_session.total_frames, runtime.replay_frame_count());

    let frames = runtime.replay_frames();
    assert!(runtime.replay_frame_count() >= 4);
    assert!(
        frames
            .iter()
            .any(|frame| frame.channel == TransmissionChannel::ReviewStream)
    );
    assert!(
        frames
            .iter()
            .any(|frame| frame.channel == TransmissionChannel::RuntimeState)
    );

    let replay_window = runtime.replay_window(2);
    assert_eq!(replay_window.frames.len(), 2);
    assert!(replay_window.review_session_loaded);
    assert_eq!(replay_window.control_count, 2);
    assert_eq!(replay_window.record_sig.as_deref(), Some("record-42"));
    assert_eq!(replay_window.playback_state, "playing");
    assert_eq!(replay_window.current_frame_index, 0);
    assert_eq!(replay_window.playback_speed, 2.5);

    let review_progress = runtime.review_progress_state();
    assert_eq!(review_progress.ctrltype, "prgctrl");
    assert_eq!(review_progress.ctrlparam, "2.5");

    let review_process = runtime.review_process_state();
    assert_eq!(review_process.ctrltype, "processctrl");
    assert_eq!(review_process.ctrlparam, "play");

    let review_params = runtime.review_param_snapshot();
    assert_eq!(review_params.review_status, "play");

    let review_range = runtime.review_range_snapshot();
    assert_eq!(review_range.simname, "sample-review-data");
    assert!(!review_range.timestamp_review_min.is_empty());
}

#[test]
fn experiment_config_updates_scene_state_and_runtime_snapshot() {
    let runtime = SharedSimulationRuntime::new();

    runtime.start_experiment(ExperimentCommand {
        doe_config_sig: "cfg-1".to_string(),
        doe_inst_signature: "sim-scene-1".to_string(),
        operate: "start".to_string(),
    });

    let payload = json!({
        "sceneConfig": {
            "sceneId": "scene-alpha",
            "description": "harbor drill",
            "coordinateReference": "EPSG:4490"
        },
        "unitPolicy": {
            "distanceUnit": "nautical_mile",
            "angleUnit": "degree",
            "velocityUnit": "knot"
        }
    });

    runtime
        .ingest_experiment_config(payload.clone())
        .expect("experiment config should be accepted");

    let inner = runtime.inner.read().expect("simulation state poisoned");
    let scene_definition = inner
        .scene_definition
        .as_ref()
        .expect("scene definition should exist");
    let unit_policy = inner
        .unit_policy
        .as_ref()
        .expect("unit policy should exist");

    assert_eq!(scene_definition.scene_id, "scene-alpha");
    assert_eq!(scene_definition.coordinate_reference, "EPSG:4490");
    assert_eq!(unit_policy.distance_unit, "nautical_mile");
    assert_eq!(unit_policy.velocity_unit, "knot");
    assert_eq!(inner.last_experiment_config.as_ref(), Some(&payload));
    drop(inner);

    let runtime_state = runtime
        .latest_runtime_state_payload()
        .expect("runtime state should exist");
    assert_eq!(runtime_state["sceneConfigured"], true);
    assert_eq!(runtime_state["hasExperimentConfig"], true);
    assert_eq!(runtime_state["sceneDefinition"]["sceneId"], "scene-alpha");
    assert_eq!(runtime_state["unitPolicy"]["distanceUnit"], "nautical_mile");

    let snapshot = runtime.runtime_snapshot();
    assert_eq!(snapshot.simid.as_deref(), Some("sim-scene-1"));
    assert!(snapshot.scene_configured);
    assert_eq!(
        snapshot
            .scene_definition
            .as_ref()
            .expect("scene definition should exist")
            .coordinate_reference,
        "EPSG:4490"
    );
    assert_eq!(
        snapshot
            .unit_policy
            .as_ref()
            .expect("unit policy should exist")
            .velocity_unit,
        "knot"
    );

    let event_window = runtime.recent_events(2);
    assert_eq!(event_window.events.len(), 2);
    assert!(event_window.total_events >= 2);
    assert_eq!(
        event_window
            .events
            .last()
            .expect("latest event should exist")
            .event_type,
        "experiment_config_ingested"
    );
}

#[test]
fn experiment_data_is_stored_and_emits_ingest_event() {
    let runtime = SharedSimulationRuntime::new();
    let payload = json!({
        "key": "value",
        "nested": { "enabled": true }
    });

    runtime.ingest_experiment_data(ExperimentDataCommand {
        data: payload.clone(),
    });

    assert_eq!(runtime.latest_experiment_data(), Some(payload));
    let mut latest_events = runtime.recent_events(1).events;
    let latest_event = latest_events.pop().expect("latest event should exist");
    assert_eq!(latest_event.event_type, "experiment_data_ingested");
    assert_eq!(latest_event.payload["topLevelKeys"][0], "key");
}

#[test]
fn script_content_and_debug_mode_are_reflected_in_runtime_snapshot() {
    let runtime = SharedSimulationRuntime::new();

    let updated_scripts = runtime.update_script_content(ScriptUpdateCommand {
        agent_id: "uav_001".to_string(),
        script_type: "axn".to_string(),
        content: "dyn_set_mode(3)".to_string(),
    });
    assert_eq!(
        updated_scripts.get("axn").map(String::as_str),
        Some("dyn_set_mode(3)")
    );
    assert_eq!(
        runtime
            .script_contents_for_agent("uav_001")
            .get("axn")
            .map(String::as_str),
        Some("dyn_set_mode(3)")
    );

    let (enabled, agent_id) = runtime.set_script_debug_mode(true, Some("uav_001".to_string()));
    assert!(enabled);
    assert_eq!(agent_id.as_deref(), Some("uav_001"));

    let snapshot = runtime.runtime_snapshot();
    assert!(snapshot.script_debug_enabled);
    assert_eq!(snapshot.script_debug_agent_id.as_deref(), Some("uav_001"));

    let runtime_state = runtime
        .latest_runtime_state_payload()
        .expect("runtime state should exist");
    assert_eq!(runtime_state["scriptDebugEnabled"], true);
    assert_eq!(runtime_state["scriptDebugAgentId"], "uav_001");

    let events = runtime.recent_events(2);
    assert_eq!(events.total_events, 2);
    assert_eq!(events.events[0].event_type, "script_content_updated");
    assert_eq!(events.events[1].event_type, "script_debug_mode_updated");
}

#[test]
fn doctrine_payload_emits_launch_event() {
    let runtime = SharedSimulationRuntime::new();
    runtime.start_experiment(ExperimentCommand {
        doe_config_sig: "cfg-launch".to_string(),
        doe_inst_signature: "sim-launch".to_string(),
        operate: "start".to_string(),
    });

    runtime.ingest_doctrine(json!({
        "doctrines": [{
            "doctKeyword": "AutoLaunch",
            "doctSignature": "doctrine-1",
            "doctOwnerAgentId": "runtime-launcher",
            "doctActions": [{
                "handlingAgentActions": [{
                    "subject": "$$Self",
                    "keyword": "Launch",
                    "timeOffset": 0,
                    "inputVar": "{\"LaunchWpk\":\"LaunchingWpk\"}"
                }]
            }]
        }]
    }));

    let events = runtime.recent_events(10).events;
    let launch = events
        .iter()
        .find(|event| event.event_type == "agent.launch")
        .expect("doctrine launch action should emit agent.launch");

    assert_eq!(launch.simid.as_deref(), Some("sim-launch"));
    assert_eq!(launch.payload["agentId"], "runtime-launcher");
    assert_eq!(launch.payload["launchRouteKeyword"], "LaunchingWpk");
    assert!(events.iter().any(|event| {
        event.event_type == "action.invoked"
            && event.payload["source"] == "doctrine"
            && event.payload["agentId"] == "runtime-launcher"
            && event.payload["actionKeyword"] == "Launch"
    }));
}

#[test]
fn script_inventory_reports_action_ooda_and_doctrine_coverage() {
    let runtime = SharedSimulationRuntime::new();

    runtime.ingest_agents(AgentBatch {
        agents: vec![AgentSeed {
            entity_id: "design-agent".to_string(),
            entity_kind: "GenericRuntimeKind".to_string(),
            payload: json!({
                "axns": [{
                    "scriptId": "action-supported",
                    "axnKeyword": "Launch",
                    "axnActivated": true,
                    "actionTypeOODA": "Launch",
                    "axnScript": [
                        "Agent._detach(\"DefaultDynamics\", LaunchRoute);"
                    ]
                }],
                "oodas": [{
                    "scriptId": "ooda-supported",
                    "oodaName": "reflection",
                    "oodaActivated": true,
                    "oodaScript": [
                        "if (Agent.event.aid == Agent.event.self_id) { return; }",
                        "Agent.smd_exists(Agent.event.modsig);"
                    ]
                }]
            }),
        }],
    });

    runtime.ingest_doctrine(json!({
        "doctrines": [{
            "doctKeyword": "ImmediateAction",
            "doctSignature": "doctrine-supported",
            "doctOwnerAgentId": "runtime-agent",
            "doctActions": [{
                "handlingAgentActions": [{
                    "subject": "$$Self",
                    "keyword": "Launch",
                    "inputVar": "{}"
                }]
            }]
        }]
    }));

    let coverage = runtime.runtime_snapshot().script_coverage;
    assert_eq!(coverage.action_total, 1);
    assert_eq!(coverage.ooda_total, 1);
    assert_eq!(coverage.doctrine_action_total, 1);
    assert_eq!(coverage.total, 3);
    assert_eq!(coverage.supported, 3);
    assert_eq!(coverage.unsupported, 0);
}

#[test]
fn doctrine_ingest_replaces_current_catalog_for_repeatable_runs() {
    let runtime = SharedSimulationRuntime::new();

    runtime.ingest_doctrine(json!({
        "doctrines": [{
            "doctSignature": "doctrine-one",
            "doctActions": [{
                "handlingAgentActions": [{
                    "subject": "$$Self",
                    "keyword": "Launch",
                    "inputVar": "{}"
                }]
            }]
        }]
    }));
    runtime.ingest_doctrine(json!({
        "doctrines": [{
            "doctSignature": "doctrine-one",
            "doctActions": [{
                "handlingAgentActions": [{
                    "subject": "$$Self",
                    "keyword": "Launch",
                    "inputVar": "{}"
                }]
            }]
        }]
    }));

    let coverage = runtime.runtime_snapshot().script_coverage;
    assert_eq!(coverage.doctrine_action_total, 1);
    assert_eq!(coverage.unsupported, 0);
}

#[test]
fn unresolved_doctrine_selector_defers_action_without_marking_script_unsupported() {
    let runtime = SharedSimulationRuntime::new();
    runtime.start_experiment(ExperimentCommand {
        doe_config_sig: "cfg-selector".to_string(),
        doe_inst_signature: "sim-selector".to_string(),
        operate: "start".to_string(),
    });

    runtime.ingest_doctrine(json!({
        "doctrines": [{
            "doctKeyword": "SelectorAction",
            "doctSignature": "doctrine-selector",
            "doctOwnerAgentId": "runtime-owner",
            "doctActions": [{
                "handlingAgentActions": [{
                    "subject": "$$SelectedAgentId",
                    "keyword": "changeStatus",
                    "inputVar": "{}"
                }]
            }]
        }]
    }));

    let events = runtime.recent_events(10).events;
    assert!(events.iter().any(|event| {
        event.event_type == "action.deferred"
            && event.payload["reason"] == "pending_selector_resolution"
            && event.payload["keyword"] == "changeStatus"
    }));
    assert!(
        !events
            .iter()
            .any(|event| event.event_type == "script.unsupported")
    );
}

#[tokio::test(flavor = "multi_thread", worker_threads = 2)]
async fn tick_loop_moves_runtime_entity_and_updates_cycle_count() {
    let runtime = SharedSimulationRuntime::new();
    {
        let mut state = runtime.inner.write().expect("simulation state poisoned");
        state.tick_interval_ms = 100;
    }

    runtime.ingest_agents(AgentBatch {
        agents: vec![AgentSeed {
            entity_id: "design-ship".to_string(),
            entity_kind: "ShipSimple".to_string(),
            payload: json!({
                "missionableDynamics": [{
                    "dynAsDefault": true,
                    "dynKeyword": "SimpleShip",
                    "dynPluginName": "iagnt_dynamics_ship_simple",
                    "dynSettings": {
                        "V_max": 15.0,
                        "port_speed": 8.0,
                        "port_azimuth": 0.0,
                        "modeSettings": []
                    }
                }],
                "axns": [],
                "rSchedulers": [],
                "vardefs": [],
                "waypoints": [],
            }),
        }],
    });
    runtime.start_experiment(ExperimentCommand {
        doe_config_sig: "cfg-tick".to_string(),
        doe_inst_signature: "sim-tick".to_string(),
        operate: "start".to_string(),
    });
    runtime.ingest_runtime_pattern(RuntimePatternCommand {
        pattern_sig: "pattern-tick".to_string(),
        pattern_name: Some("tick".to_string()),
        pattern_name_i18n: None,
        pattern_note: None,
        pattern_agents: vec![RuntimePatternAgentCommand {
            agent_id: "runtime-ship-1".to_string(),
            agent_inst_id: Some("inst-1".to_string()),
            agent_entity_id: Some("entity-1".to_string()),
            agent_key: Some("ShipSimple".to_string()),
            instance_name: Some("ship-1".to_string()),
            agent_label: None,
            asm_parent_path: None,
            azimuth: Some(0.0),
            speed0: Some(8.0),
            iffcode: None,
            cluster_codes: Vec::new(),
            waypoints_index_active: Some(0),
            ncycles: Some(1),
            waypoints_count: 0,
            payload: json!({"agentId": "runtime-ship-1", "waypoints": []}),
        }],
        timelines: Vec::new(),
        audit: None,
    });

    tokio::time::sleep(std::time::Duration::from_millis(350)).await;
    runtime.apply_progress(ProgressCommand {
        ctrltype: "processctrl".to_string(),
        ctrlparam: "stop".to_string(),
        simid: Some("sim-tick".to_string()),
    });
    tokio::time::sleep(std::time::Duration::from_millis(50)).await;

    let state = runtime.inner.read().expect("simulation state poisoned");
    let entity = state
        .runtime_entity_catalog
        .entities
        .iter()
        .find(|entity| entity.entity_id == "runtime-ship-1")
        .expect("runtime entity should exist");
    let x = entity.payload["position_meters"][0]
        .as_f64()
        .unwrap_or_default();
    assert!(x > 0.0);
    assert!(state.cycle_count >= 2);
    assert!(state.tick_handle.is_none());
    drop(state);

    let events = runtime.recent_events(20);
    assert!(
        events
            .events
            .iter()
            .any(|event| event.event_type == "agent.movement")
    );
}

#[tokio::test(flavor = "multi_thread", worker_threads = 2)]
async fn mounted_launch_capable_child_follows_parent_until_released() {
    let runtime = SharedSimulationRuntime::new();
    {
        let mut state = runtime.inner.write().expect("simulation state poisoned");
        state.tick_interval_ms = 100;
    }

    runtime.ingest_agents(AgentBatch {
        agents: vec![
            AgentSeed {
                entity_id: "design-carrier".to_string(),
                entity_kind: "Carrier".to_string(),
                payload: json!({
                    "missionableDynamics": [{
                        "dynAsDefault": true,
                        "dynKeyword": "SimpleShip",
                        "dynPluginName": "iagnt_dynamics_ship_simple",
                        "dynSettings": {
                            "V_max": 15.0,
                            "port_speed": 8.0,
                            "port_azimuth": 0.0,
                            "modeSettings": []
                        }
                    }],
                    "axns": [],
                    "waypoints": [],
                }),
            },
            AgentSeed {
                entity_id: "design-effector".to_string(),
                entity_kind: "Effector".to_string(),
                payload: json!({
                    "missionableDynamics": [{
                        "dynAsDefault": true,
                        "dynKeyword": "MissileProNav",
                        "dynPluginName": "iagnt_dynamics_missile_targeting",
                        "dynSettings": {
                            "missileConfigs": {
                                "launch_speed": 0.012,
                                "max_speed": 0.035,
                                "hit_radius_m": 0.001
                            },
                            "modeSettings": [{
                                "modeIndex": 0,
                                "modeKeyword": "Launch",
                                "modeParamType": "DoubleVector"
                            }]
                        }
                    }],
                    "axns": [{
                        "axnKeyword": "Launch",
                        "axnActivated": true,
                        "vardefs": [],
                        "axnScript": [
                            "dyn_set_mode(Agent, \"MissileProNav\", 0, Numbers([1, 0, 0, 0.012]), true);"
                        ]
                    }],
                    "waypoints": [],
                }),
            },
        ],
    });
    runtime.ingest_runtime_pattern(RuntimePatternCommand {
        pattern_sig: "pattern-mounted".to_string(),
        pattern_name: Some("mounted".to_string()),
        pattern_name_i18n: None,
        pattern_note: None,
        pattern_agents: vec![
            RuntimePatternAgentCommand {
                agent_id: "carrier-1".to_string(),
                agent_inst_id: None,
                agent_entity_id: None,
                agent_key: Some("Carrier".to_string()),
                instance_name: None,
                agent_label: None,
                asm_parent_path: Some("carrier-1".to_string()),
                azimuth: Some(0.0),
                speed0: Some(8.0),
                iffcode: None,
                cluster_codes: Vec::new(),
                waypoints_index_active: None,
                ncycles: None,
                waypoints_count: 0,
                payload: json!({"agentId": "carrier-1", "asmParentPath": "carrier-1"}),
            },
            RuntimePatternAgentCommand {
                agent_id: "effector-1".to_string(),
                agent_inst_id: None,
                agent_entity_id: None,
                agent_key: Some("Effector".to_string()),
                instance_name: None,
                agent_label: None,
                asm_parent_path: Some("carrier-1/effector-1".to_string()),
                azimuth: Some(0.0),
                speed0: Some(12.0),
                iffcode: None,
                cluster_codes: Vec::new(),
                waypoints_index_active: None,
                ncycles: None,
                waypoints_count: 0,
                payload: json!({
                    "agentId": "effector-1",
                    "asmParentPath": "carrier-1/effector-1",
                    "waypoints": [{
                        "wpsKeyword": "LaunchingWpk",
                        "wps": [
                            { "wpsCore": [10.0, 10.0, 0.0, 1, 0] },
                            { "wpsCore": [20.0, 20.0, 0.0, 1, 30] }
                        ]
                    }]
                }),
            },
        ],
        timelines: Vec::new(),
        audit: None,
    });
    runtime.start_experiment(ExperimentCommand {
        doe_config_sig: "cfg-mounted".to_string(),
        doe_inst_signature: "sim-mounted".to_string(),
        operate: "start".to_string(),
    });

    tokio::time::sleep(std::time::Duration::from_millis(350)).await;
    runtime.apply_progress(ProgressCommand {
        ctrltype: "processctrl".to_string(),
        ctrlparam: "stop".to_string(),
        simid: Some("sim-mounted".to_string()),
    });
    tokio::time::sleep(std::time::Duration::from_millis(50)).await;

    let state = runtime.inner.read().expect("simulation state poisoned");
    let carrier = state
        .runtime_entity_catalog
        .entities
        .iter()
        .find(|entity| entity.entity_id == "carrier-1")
        .expect("carrier should exist");
    let effector = state
        .runtime_entity_catalog
        .entities
        .iter()
        .find(|entity| entity.entity_id == "effector-1")
        .expect("mounted effector should exist");
    assert_eq!(effector.payload["mounted"], true);
    assert_eq!(effector.payload["mountedToAgentId"], "carrier-1");
    assert_eq!(effector.payload["releasedFromParent"], false);
    assert_eq!(effector.payload["scalar_speed_mps"], 0.0);
    assert_eq!(effector.payload["rtLon"], carrier.payload["rtLon"]);
    assert_eq!(effector.payload["rtLat"], carrier.payload["rtLat"]);
    drop(state);

    let events = runtime.recent_events(80);
    assert!(events.events.iter().any(|event| {
        event.event_type == "agent.movement" && event.payload["agentId"] == "carrier-1"
    }));
    assert!(!events.events.iter().any(|event| {
        event.event_type == "agent.movement" && event.payload["agentId"] == "effector-1"
    }));

    let carrier_lon = {
        let state = runtime.inner.read().expect("simulation state poisoned");
        state
            .runtime_entity_catalog
            .entities
            .iter()
            .find(|entity| entity.entity_id == "carrier-1")
            .and_then(|entity| entity.payload["rtLon"].as_f64())
            .expect("carrier lon should be available")
    };
    runtime.apply_poi_command(PoiCommand {
        agent_id: Some("effector-1".to_string()),
        parameters: vec![PoiCommandParameter {
            axn_keyword: "Launch".to_string(),
            axn_vars: vec![
                json!({
                    "target_lon": carrier_lon + 1.0,
                    "target_lat": 0.25,
                    "target_hgt": 0.0,
                    "launch_speed": 0.012,
                })
                .to_string(),
            ],
        }],
        ..PoiCommand::default()
    });

    let state = runtime.inner.read().expect("simulation state poisoned");
    let released = state
        .runtime_entity_catalog
        .entities
        .iter()
        .find(|entity| entity.entity_id == "effector-1")
        .expect("released effector should exist");
    assert_eq!(released.payload["mounted"], false);
    assert_eq!(released.payload["releasedFromParent"], true);
    let released_lon = released.payload["rtLon"].as_f64().unwrap_or_default();
    let released_lat = released.payload["rtLat"].as_f64().unwrap_or_default();
    assert!((released_lon - carrier_lon).abs() < 1e-9);
    assert!(released_lat.abs() < 1e-9);
    let launch_route = released.payload["waypoints"][0]["wps"]
        .as_array()
        .expect("launch route points should exist");
    assert_eq!(launch_route[0]["wpsCore"][0], json!(carrier_lon));
    assert_eq!(launch_route[0]["wpsCore"][1], json!(0.0));
    assert_eq!(launch_route[0]["wpsCore"][2], json!(0.0));
    assert_eq!(launch_route[1]["wpsCore"][0], json!(carrier_lon + 1.0));
    assert_eq!(launch_route[1]["wpsCore"][1], json!(0.25));
    assert_eq!(launch_route[1]["wpsCore"][2], json!(0.0));
    drop(state);

    let launch_event = runtime
        .recent_events(20)
        .events
        .into_iter()
        .find(|event| event.event_type == "agent.launch")
        .expect("launch action should emit agent.launch");
    assert_eq!(
        launch_event.payload["actionParams"]["target_lon"],
        json!(carrier_lon + 1.0)
    );
    assert_eq!(
        launch_event.payload["actionParams"]["target_lat"],
        json!(0.25)
    );
}

#[test]
fn progress_controls_update_runtime_and_review_speed_queries() {
    let runtime = SharedSimulationRuntime::new();

    runtime.start_experiment(ExperimentCommand {
        doe_config_sig: "cfg-ctrl".to_string(),
        doe_inst_signature: "sim-ctrl".to_string(),
        operate: "start".to_string(),
    });

    assert_eq!(runtime.runtime_process_state().ctrlparam, "start");
    let runtime_params = runtime.runtime_param_snapshot();
    assert_eq!(runtime_params.step_interval, 100);
    assert_eq!(runtime_params.step_freq, 10.0);
    assert_eq!(runtime_params.review_speed, 0.0);

    let runtime_progress = runtime.apply_progress(ProgressCommand {
        ctrltype: "prgctrl".to_string(),
        ctrlparam: "2.5".to_string(),
        simid: Some("sim-ctrl".to_string()),
    });
    assert_eq!(runtime_progress.ctrlparam_status.as_deref(), Some("ok"));
    assert_eq!(runtime.runtime_progress_state().ctrlparam, "2.5");
    let runtime_params = runtime.runtime_param_snapshot();
    assert_eq!(runtime_params.step_interval, 100);
    assert_eq!(runtime_params.step_freq, 10.0);
    assert_eq!(runtime_params.step_dt, 0.25);
    assert_eq!(runtime_params.one_second_sim_step_second, 2.5);

    runtime.apply_progress(ProgressCommand {
        ctrltype: "processctrl".to_string(),
        ctrlparam: "pause".to_string(),
        simid: Some("sim-ctrl".to_string()),
    });
    assert_eq!(runtime.runtime_process_state().ctrlparam, "pause");

    runtime.load_review(ReviewLoadCommand {
        reviewdata: "review-ctrl".to_string(),
        operate: "review".to_string(),
    });
    let review_progress = runtime.control_review(ReviewControlCommand {
        ctrltype: "prgctrl".to_string(),
        ctrlparam: "4".to_string(),
        simid: Some("sim-ctrl".to_string()),
        record_sig: Some("record-7".to_string()),
    });
    assert_eq!(review_progress.ctrlparam_status.as_deref(), Some("ok"));
    assert_eq!(runtime.review_progress_state().ctrlparam, "4");
    assert_eq!(runtime.review_process_state().ctrlparam, "loaded");

    runtime.control_review(ReviewControlCommand {
        ctrltype: "processctrl".to_string(),
        ctrlparam: "play".to_string(),
        simid: Some("sim-ctrl".to_string()),
        record_sig: Some("record-7".to_string()),
    });
    assert_eq!(runtime.review_process_state().ctrlparam, "play");

    let review_params = runtime.review_param_snapshot();
    assert_eq!(review_params.review_speed, 4.0);
    assert_eq!(review_params.review_status, "play");
}

#[test]
fn handle_agent_assignments_are_persisted_and_visible() {
    let runtime = SharedSimulationRuntime::new();

    let results = runtime.apply_handle_agent_assignments(vec![HandleAgentAssignment {
        handle_id: "handle-1".to_string(),
        target_id: "target-1".to_string(),
        handleagents_id: vec!["agent-a".to_string(), "agent-b".to_string()],
    }]);

    assert_eq!(results.len(), 1);
    assert!(results[0].status);
    assert_eq!(results[0].handle_id, "handle-1");

    let assignments = runtime.handle_agent_assignments();
    assert_eq!(assignments.len(), 1);
    assert_eq!(assignments[0].target_id, "target-1");
    assert_eq!(
        assignments[0].handleagents_id,
        vec!["agent-a".to_string(), "agent-b".to_string()]
    );

    let events = runtime.recent_events(5);
    assert!(
        events
            .events
            .iter()
            .any(|event| event.event_type == "handle_agents_updated")
    );
}

#[test]
fn record_ctrl_and_simulation_range_follow_runtime_events() {
    let runtime = SharedSimulationRuntime::new();

    runtime.start_experiment(ExperimentCommand {
        doe_config_sig: "cfg-range".to_string(),
        doe_inst_signature: "sim-range".to_string(),
        operate: "start".to_string(),
    });
    assert!(!runtime.record_enabled());
    assert!(runtime.set_record_enabled(true));
    assert!(runtime.record_enabled());

    let range = runtime.simulation_range_snapshot();
    assert_eq!(range.simname, "sim-range");
    assert!(!range.timestamp_min.is_empty());
    assert_eq!(range.time_min, "00 00:00:00.000");
}

#[test]
fn formations_are_ingested_and_queryable() {
    let runtime = SharedSimulationRuntime::new();

    runtime.ingest_formation(json!({
        "formations": [{
            "formationSig": "formation-alpha",
            "formationCode": "ALPHA",
            "formationName": "Alpha",
            "formationPattern": 2,
            "formationMembers": [{
                "agentId": "agent-1",
                "agentOffsetx": 10.0,
                "agentOffsety": 5.0,
                "isMainRoot": true,
                "memberLevelPath": "/0",
                "memberIndex": 0
            }]
        }]
    }));

    let formations = runtime.formations();
    assert_eq!(formations.len(), 1);
    assert_eq!(formations[0].formation_sig, "formation-alpha");
    assert_eq!(formations[0].formation_members[0].agent_id, "agent-1");

    let events = runtime.recent_events(2);
    assert_eq!(
        events
            .events
            .last()
            .expect("latest event should exist")
            .event_type,
        "formation_ingested"
    );
}

#[test]
fn agent_trans_and_sensingmedia_info_use_runtime_state() {
    let runtime = SharedSimulationRuntime::new();

    runtime.ingest_agents(AgentBatch {
        agents: vec![AgentSeed {
            entity_id: "agent-1".to_string(),
            entity_kind: "sensor".to_string(),
            payload: json!({
                "fldmds": [{
                    "smds": [{
                        "fldid": "sm-1",
                        "modsig": "200",
                        "pitch": 15.0,
                        "azimuth": 30.0,
                        "radius": 1200.0
                    }]
                }]
            }),
        }],
    });

    runtime.ingest_runtime_pattern(RuntimePatternCommand {
        pattern_sig: "pattern-sensor".to_string(),
        pattern_name: None,
        pattern_name_i18n: None,
        pattern_note: None,
        pattern_agents: vec![RuntimePatternAgentCommand {
            agent_id: "agent-1".to_string(),
            agent_inst_id: None,
            agent_entity_id: None,
            agent_key: Some("sensor".to_string()),
            instance_name: None,
            agent_label: None,
            asm_parent_path: None,
            azimuth: Some(30.0),
            speed0: None,
            iffcode: None,
            cluster_codes: Vec::new(),
            waypoints_index_active: None,
            ncycles: None,
            waypoints_count: 0,
            payload: json!({
                "agentId": "agent-1",
                "lon": 113.2,
                "lat": 23.1,
                "hgt": 500.0,
                "ref": 1,
                "detectedTargets": [{
                    "targetId": "target-9",
                    "modsig": "200"
                }]
            }),
        }],
        timelines: Vec::new(),
        audit: None,
    });

    let trans = runtime.apply_agent_trans("agent-1".to_string(), "200".to_string(), true, true);
    assert_eq!(trans.statuserror, "succeed");
    assert_eq!(trans.detected_target_ids, vec!["target-9".to_string()]);

    let trans_target = runtime.apply_agent_trans_target(
        "agent-1".to_string(),
        "200".to_string(),
        "target-9".to_string(),
    );
    assert_eq!(
        trans_target.curselect_target_id.as_deref(),
        Some("target-9")
    );

    let sensing_info =
        runtime.agent_sensingmedia_info("agent-1".to_string(), "sm-1".to_string(), 1, 6);
    assert_eq!(sensing_info.sensor_pitch, 15.0);
    assert_eq!(sensing_info.sensor_center_ref, 1);
    assert_eq!(sensing_info.coordinate_freqs.len(), 6);
}

#[test]
fn legacy_agents_dt_and_script_version_queries_are_supported() {
    let runtime = SharedSimulationRuntime::new();

    runtime.ingest_runtime_pattern(RuntimePatternCommand {
        pattern_sig: "pattern-dt".to_string(),
        pattern_name: None,
        pattern_name_i18n: None,
        pattern_note: None,
        pattern_agents: vec![RuntimePatternAgentCommand {
            agent_id: "agent-dt-1".to_string(),
            agent_inst_id: None,
            agent_entity_id: None,
            agent_key: Some("uav".to_string()),
            instance_name: None,
            agent_label: None,
            asm_parent_path: None,
            azimuth: None,
            speed0: None,
            iffcode: None,
            cluster_codes: Vec::new(),
            waypoints_index_active: None,
            ncycles: Some(3),
            waypoints_count: 0,
            payload: json!({"agentId": "agent-dt-1", "dt": 0.5}),
        }],
        timelines: Vec::new(),
        audit: None,
    });

    let defaults = runtime.agents_dt();
    assert_eq!(defaults.len(), 1);
    assert_eq!(defaults[0].agent_id, "agent-dt-1");
    assert_eq!(defaults[0].dt, 0.5);
    assert_eq!(defaults[0].ncycles, 3);
    assert_eq!(runtime.script_version_code(), 1);

    let updated = runtime.set_agents_dt(vec![AgentDtSnapshot {
        agent_id: "agent-dt-1".to_string(),
        type_name: "set_dt_ncycles".to_string(),
        dt: 0.25,
        ncycles: 8,
        status: String::new(),
    }]);
    assert_eq!(updated[0].status, "successed");
    assert_eq!(runtime.agents_dt()[0].dt, 0.25);
    assert_eq!(runtime.agents_dt()[0].ncycles, 8);

    assert_eq!(runtime.set_script_version_code(2), 2);
    assert_eq!(runtime.script_version_code(), 2);
}

#[test]
fn agent_operate_reports_known_runtime_agents() {
    let runtime = SharedSimulationRuntime::new();

    runtime.ingest_runtime_pattern(RuntimePatternCommand {
        pattern_sig: "pattern-operate".to_string(),
        pattern_name: None,
        pattern_name_i18n: None,
        pattern_note: None,
        pattern_agents: vec![RuntimePatternAgentCommand {
            agent_id: "agent-op-1".to_string(),
            agent_inst_id: None,
            agent_entity_id: None,
            agent_key: Some("ship".to_string()),
            instance_name: None,
            agent_label: None,
            asm_parent_path: None,
            azimuth: None,
            speed0: None,
            iffcode: None,
            cluster_codes: Vec::new(),
            waypoints_index_active: None,
            ncycles: None,
            waypoints_count: 0,
            payload: json!({"agentId": "agent-op-1"}),
        }],
        timelines: Vec::new(),
        audit: None,
    });

    assert!(runtime.apply_agent_operate("agent-op-1".to_string(), "pause".to_string()));
    assert!(!runtime.apply_agent_operate("missing-agent".to_string(), "pause".to_string()));
    assert!(
        runtime
            .recent_events(10)
            .events
            .iter()
            .any(|event| event.event_type == "agent_operate_applied")
    );
}

#[test]
fn formations_agents_changes_support_move_append_and_remove_flows() {
    let runtime = SharedSimulationRuntime::new();

    runtime.ingest_formation(json!({
        "formations": [{
            "formationSig": "formation-alpha",
            "formationCode": "ALPHA",
            "formationName": "Alpha",
            "formationMembers": [{
                "agentId": "agent-1",
                "isMainRoot": true,
                "memberLevelPath": "/0",
                "memberIndex": 0
            }]
        }]
    }));

    let appended = runtime.apply_formations_agents_changes(vec![FormationAgentsChangeSnapshot {
        formationstr: "formation-bravo".to_string(),
        formationcode: "BRAVO".to_string(),
        agentid: String::new(),
        operate: "append_formation".to_string(),
        benableautocreatefromation: false,
        status: 0,
    }]);
    assert_eq!(appended[0].status, 1);

    let moved = runtime.apply_formations_agents_changes(vec![
        FormationAgentsChangeSnapshot {
            formationstr: "formation-bravo".to_string(),
            formationcode: "BRAVO".to_string(),
            agentid: "agent-1".to_string(),
            operate: "moveto_sig".to_string(),
            benableautocreatefromation: false,
            status: 0,
        },
        FormationAgentsChangeSnapshot {
            formationstr: "AUTO".to_string(),
            formationcode: "AUTO".to_string(),
            agentid: "agent-2".to_string(),
            operate: "moveto_sig".to_string(),
            benableautocreatefromation: true,
            status: 0,
        },
    ]);
    assert_eq!(moved[0].status, 1);
    assert_eq!(moved[1].status, 1);

    let formations = runtime.formations();
    let bravo = formations
        .iter()
        .find(|formation| formation.formation_sig == "formation-bravo")
        .expect("formation-bravo should exist");
    assert_eq!(bravo.formation_members.len(), 1);
    assert_eq!(bravo.formation_members[0].agent_id, "agent-1");

    let auto = formations
        .iter()
        .find(|formation| formation.formation_sig == "AUTO")
        .expect("auto formation should exist");
    assert_eq!(auto.formation_code, "AUTO");
    assert_eq!(auto.formation_members[0].agent_id, "agent-2");

    let removed = runtime.apply_formations_agents_changes(vec![
        FormationAgentsChangeSnapshot {
            formationstr: "formation-bravo".to_string(),
            formationcode: "BRAVO".to_string(),
            agentid: "agent-1".to_string(),
            operate: "removefrom_sig".to_string(),
            benableautocreatefromation: false,
            status: 0,
        },
        FormationAgentsChangeSnapshot {
            formationstr: "AUTO".to_string(),
            formationcode: String::new(),
            agentid: String::new(),
            operate: "remove_formation_by_sig".to_string(),
            benableautocreatefromation: false,
            status: 0,
        },
    ]);
    assert_eq!(removed[0].status, 1);
    assert_eq!(removed[1].status, 1);

    let final_formations = runtime.formations();
    assert!(
        final_formations
            .iter()
            .all(|formation| formation.formation_sig != "AUTO")
    );
    let bravo_after_remove = final_formations
        .iter()
        .find(|formation| formation.formation_sig == "formation-bravo")
        .expect("formation-bravo should still exist");
    assert!(bravo_after_remove.formation_members.is_empty());

    assert!(
        runtime
            .recent_events(10)
            .events
            .iter()
            .any(|event| event.event_type == "formations_agents_updated")
    );
}

#[test]
fn tracked_events_page_returns_latest_matching_events_first() {
    let runtime = SharedSimulationRuntime::new();
    let mut state = runtime.inner.write().expect("simulation state poisoned");

    SharedSimulationRuntime::push_event(
        &mut state,
        "experiment_started",
        Some("sim-track".to_string()),
        json!({}),
    );
    SharedSimulationRuntime::push_event(
        &mut state,
        "sensor.add",
        Some("sim-track".to_string()),
        json!({ "entityId": "a", "sensorId": "s1" }),
    );
    SharedSimulationRuntime::push_event(
        &mut state,
        "plugin_tick_emitted",
        Some("sim-track".to_string()),
        json!({}),
    );
    SharedSimulationRuntime::push_event(
        &mut state,
        "agent.movement",
        Some("sim-track".to_string()),
        json!({ "agentId": "a", "cycleCount": 1 }),
    );
    SharedSimulationRuntime::push_event(
        &mut state,
        "sensor.remove",
        Some("sim-track".to_string()),
        json!({ "entityId": "a", "sensorId": "s1" }),
    );
    SharedSimulationRuntime::push_event(
        &mut state,
        "agent.update",
        Some("sim-track".to_string()),
        json!({ "entityId": "a", "targetId": "b" }),
    );
    drop(state);

    let (total, page, first_page) = runtime.tracked_events_page(1, 2);
    assert_eq!(total, 3);
    assert_eq!(page, 1);
    assert_eq!(first_page.len(), 2);
    assert_eq!(first_page[0].event_type, "agent.update");
    assert_eq!(first_page[1].event_type, "sensor.remove");

    let (_, second_page, older_page) = runtime.tracked_events_page(2, 2);
    assert_eq!(second_page, 2);
    assert_eq!(older_page.len(), 1);
    assert_eq!(older_page[0].event_type, "sensor.add");
}

#[test]
fn runtime_event_stream_uses_event_engine_sequence_and_metadata() {
    let runtime = SharedSimulationRuntime::new();
    let mut state = runtime.inner.write().expect("simulation state poisoned");

    SharedSimulationRuntime::push_event(
        &mut state,
        "sensor.add",
        Some("sim-event-engine".to_string()),
        json!({ "entityId": "target", "sensorId": "sensor-1" }),
    );
    SharedSimulationRuntime::push_event(
        &mut state,
        "ooda.triggered",
        Some("sim-event-engine".to_string()),
        json!({ "scriptId": "ooda-1" }),
    );

    assert_eq!(state.event_log.count(), 2);
    let first = &state.event_log.events[0];
    let second = &state.event_log.events[1];
    assert_ne!(first.event_id, second.event_id);
    assert!(first.sequence_id < second.sequence_id);

    let latest = state
        .transmission_bus
        .latest_by_channel(TransmissionChannel::EventStream)
        .expect("event stream should publish latest event");
    assert_eq!(latest.payload["eventType"], "ooda.triggered");
    assert_eq!(latest.payload["sequenceId"], json!(second.sequence_id));
    assert!(latest.payload.get("metadata").is_some());
}

#[test]
fn restart_active_experiment_clears_event_history_and_restarts_state() {
    let runtime = SharedSimulationRuntime::new();

    runtime.start_experiment(ExperimentCommand {
        doe_config_sig: "cfg-restart".to_string(),
        doe_inst_signature: "sim-restart".to_string(),
        operate: "start".to_string(),
    });
    runtime.ingest_experiment_data(ExperimentDataCommand {
        data: json!({ "name": "restart" }),
    });
    runtime.ingest_doctrine(json!({
        "doctrines": [{
            "doctKeyword": "AutoLaunch",
            "doctSignature": "doctrine-restart",
            "doctOwnerAgentId": "runtime-launcher",
            "doctActions": [{
                "handlingAgentActions": [{
                    "subject": "$$Self",
                    "keyword": "Launch",
                    "inputVar": "{\"LaunchWpk\":\"LaunchingWpk\"}"
                }]
            }]
        }]
    }));

    let before = runtime.recent_events(20).total_events;
    assert!(before >= 2);

    runtime
        .restart_active_experiment()
        .expect("restart should succeed");

    let after = runtime.recent_events(20);
    assert!(after.total_events < before);
    assert_eq!(
        after.events.first().map(|event| event.event_type.as_str()),
        Some("experiment_restarted")
    );
    assert!(
        after
            .events
            .iter()
            .any(|event| event.event_type == "agent.launch")
    );
    assert_eq!(
        runtime
            .active_experiment()
            .map(|command| command.doe_inst_signature),
        Some("sim-restart".to_string())
    );
    assert_eq!(runtime.runtime_process_state().ctrlparam, "start");
}
