use std::collections::BTreeMap;

use serde_json::json;

use gaeactor_core::{
    AgentSensingCoordinateSnapshot, AgentSensingMediaInfoSnapshot, ControlStateSnapshot,
    EventWindow, ExperimentCommand, FormationMemberSnapshot, FormationSnapshot,
    HandleAgentAssignment, ReplayFrameRecord, ReplayWindow, ReviewParamSnapshot,
    ReviewRangeSnapshot, RuntimePatternAgentCommand, RuntimePatternCommand, RuntimeSnapshot,
    SceneSnapshot, SimulationEventRecord, SimulationRangeSnapshot, UnitPolicySnapshot,
};
use gaeactor_entity::EntityRecord;

use super::{
    map_action_metrics, map_action_script_check, map_agent_formations_query, map_agent_list,
    map_agent_loaded_infos, map_agent_query_status, map_agent_sensingmedia_info, map_attach_agents,
    map_check_route_path, map_control_state, map_edge_infos, map_edge_infos_path_query,
    map_edge_infos_query, map_event_window, map_events_num, map_events_page_query,
    map_experiment_config, map_experiment_data, map_flight_query, map_flight_review_query,
    map_formations_agents_query, map_formations_query, map_loaded_experiment_configs,
    map_loaded_instances, map_ooda_script_check, map_pattern_loaded_instances, map_poi_command,
    map_poi_command_rsa_payload, map_replay_window, map_review_param_snapshot,
    map_review_range_snapshot, map_running_speed_snapshot, map_runtime_snapshot,
    map_script_content, map_script_content_response, map_script_debug_mode, map_script_version,
    map_sensing_media_query, map_sensing_query, map_simulation_range_snapshot, map_target_query,
};
use crate::dto::{
    ActionScriptDto, AgentInputDto, AgentListDto, ExperimentDataDto, FormationQueryItemDto,
    GeoDataDto, GeoLineFeatureDto, GeoLineGeometryDto, GeoLinePropertiesDto, OodaScriptDto,
    PoiCmdDto, PoiCmdParameterDto, ScriptContentDto, ScriptDebugModeDto,
};

#[test]
fn map_agent_list_preserves_identity_and_payload_shape() {
    let batch = map_agent_list(AgentListDto {
        agents: vec![AgentInputDto {
            agent_inst_id: Some("inst-001".to_string()),
            agent_key: Some("ship-destroyer".to_string()),
            entity_signature: Some("entity-001".to_string()),
            agent_name: Some("Destroyer".to_string()),
            agent_type: Some("Instagent".to_string()),
            waypoints: vec![json!({"lon": 121.5, "lat": 31.2})],
            extra: [("agentDesc".to_string(), json!("surface combatant"))]
                .into_iter()
                .collect(),
            ..AgentInputDto::default()
        }],
    });

    assert_eq!(batch.agent_count(), 1);
    assert_eq!(batch.agents[0].entity_id, "inst-001");
    assert_eq!(batch.agents[0].entity_kind, "ship-destroyer");
    assert_eq!(batch.agents[0].payload["agentInstId"], "inst-001");
    assert_eq!(batch.agents[0].payload["agentDesc"], "surface combatant");
    assert_eq!(batch.agents[0].payload["waypoints"][0]["lon"], 121.5);
}

#[test]
fn map_poi_command_preserves_action_payload() {
    let command = map_poi_command(PoiCmdDto {
        record_sig: Some("record-1".to_string()),
        agent_id: Some("runtime-uav-1".to_string()),
        parameters: vec![PoiCmdParameterDto {
            axn_keyword: Some("uavctbr_point_flight".to_string()),
            axn_vars: vec![
                r#"{"point_lon":113.29}"#.to_string(),
                r#"{"point_lat":23.38}"#.to_string(),
            ],
        }],
        ..PoiCmdDto::default()
    });

    assert_eq!(command.record_sig.as_deref(), Some("record-1"));
    assert_eq!(command.agent_id.as_deref(), Some("runtime-uav-1"));
    assert_eq!(command.parameters.len(), 1);
    assert_eq!(command.parameters[0].axn_keyword, "uavctbr_point_flight");
    assert_eq!(command.parameters[0].axn_vars.len(), 2);
}

#[test]
fn map_experiment_config_preserves_raw_payload() {
    let payload = json!({
        "sceneId": "scene-1",
        "unitPolicy": {
            "distanceUnit": "meter"
        }
    });

    assert_eq!(map_experiment_config(payload.clone()), payload);
}

#[test]
fn map_experiment_data_wraps_payload_for_runtime_storage() {
    let command = map_experiment_data(ExperimentDataDto {
        data: json!({
            "key": "value",
            "nested": { "enabled": true }
        }),
    });

    assert_eq!(command.data["nested"]["enabled"], true);
}

#[test]
fn map_runtime_snapshot_preserves_scene_summary() {
    let snapshot = map_runtime_snapshot(RuntimeSnapshot {
        status: "running".to_string(),
        simid: Some("sim-1".to_string()),
        scene_configured: true,
        scene_definition: Some(SceneSnapshot {
            scene_id: "scene-1".to_string(),
            description: "demo".to_string(),
            coordinate_reference: "EPSG:4326".to_string(),
        }),
        unit_policy: Some(UnitPolicySnapshot {
            distance_unit: "meter".to_string(),
            angle_unit: "degree".to_string(),
            velocity_unit: "meter_per_second".to_string(),
        }),
        has_experiment_config: true,
        script_debug_enabled: true,
        script_debug_agent_id: Some("runtime-uav-1".to_string()),
        ..RuntimeSnapshot::default()
    });

    assert_eq!(snapshot.status, "running");
    assert_eq!(snapshot.simid.as_deref(), Some("sim-1"));
    assert!(snapshot.scene_configured);
    assert_eq!(
        snapshot
            .scene_definition
            .as_ref()
            .expect("scene definition should exist")
            .scene_id,
        "scene-1"
    );
    assert_eq!(
        snapshot
            .unit_policy
            .as_ref()
            .expect("unit policy should exist")
            .velocity_unit,
        "meter_per_second"
    );
    assert!(snapshot.script_debug_enabled);
    assert_eq!(
        snapshot.script_debug_agent_id.as_deref(),
        Some("runtime-uav-1")
    );
}

#[test]
fn map_script_content_merges_legacy_lines_into_runtime_update_command() {
    let command = map_script_content(ScriptContentDto {
        agent_id: "uav-001".to_string(),
        script_type: "axn".to_string(),
        script_content: vec!["line-1".to_string(), "line-2".to_string()],
        ..ScriptContentDto::default()
    });

    assert_eq!(command.agent_id, "uav-001");
    assert_eq!(command.script_type, "axn");
    assert_eq!(command.content, "line-1\nline-2");
}

#[test]
fn map_script_debug_mode_supports_legacy_print_switch() {
    let (enabled, agent_id) = map_script_debug_mode(ScriptDebugModeDto {
        enabled: None,
        agent_id: Some("uav-001".to_string()),
        script_debug_print_mode: Some(1),
    });

    assert!(enabled);
    assert_eq!(agent_id.as_deref(), Some("uav-001"));
}

#[test]
fn map_script_content_response_filters_selected_script() {
    let response = map_script_content_response(
        "uav-001".to_string(),
        Some("axn".to_string()),
        BTreeMap::from([
            ("axn".to_string(), "dyn_set_mode(3)".to_string()),
            ("ooda".to_string(), "observe();".to_string()),
        ]),
    );

    assert_eq!(response.agent_id, "uav-001");
    assert_eq!(response.legacy_agent_id, "uav-001");
    assert_eq!(response.script_id.as_deref(), Some("axn"));
    assert_eq!(response.scripts.len(), 1);
    assert_eq!(
        response.scripts.get("axn").map(String::as_str),
        Some("dyn_set_mode(3)")
    );
}

#[test]
fn map_poi_command_rsa_payload_accepts_base64_json_fallback() {
    let dto = crate::dto::PoiCmdRsaDto {
        payload: "eyJhZ2VudElkIjoiMSJ9".to_string(),
        key_path: String::new(),
        padding: String::new(),
    };

    let payload = map_poi_command_rsa_payload(&dto).expect("payload should decode");
    assert_eq!(payload.agent_id.as_deref(), Some("1"));
}

#[test]
fn map_event_window_preserves_latest_event_payload() {
    let window = map_event_window(EventWindow {
        total_events: 3,
        events: vec![SimulationEventRecord {
            event_id: "evt-1".to_string(),
            event_type: "experiment_started".to_string(),
            simid: Some("sim-1".to_string()),
            payload: json!({"status": "running"}),
            timestamp_ms: 1000,
        }],
    });

    assert_eq!(window.total_events, 3);
    assert_eq!(window.events.len(), 1);
    assert_eq!(window.events[0].event_type, "experiment_started");
    assert_eq!(window.events[0].payload["status"], "running");
}

#[test]
fn map_replay_window_preserves_frame_and_review_summary() {
    let window = map_replay_window(ReplayWindow {
        total_frames: 8,
        frames: vec![ReplayFrameRecord {
            frame_index: 7,
            channel: "runtime_state".to_string(),
            simid: Some("sim-1".to_string()),
            payload: json!({"sceneConfigured": true}),
        }],
        review_session_loaded: true,
        loaded_review_bytes: 128,
        control_count: 2,
        record_sig: Some("record-1".to_string()),
        last_ctrltype: Some("review".to_string()),
        last_ctrlparam: Some("play".to_string()),
        playback_state: "paused".to_string(),
        current_frame_index: 3,
        playback_speed: 2.0,
    });

    assert_eq!(window.total_frames, 8);
    assert_eq!(window.frames[0].frame_index, 7);
    assert_eq!(window.frames[0].channel, "runtime_state");
    assert!(window.review_session_loaded);
    assert_eq!(window.record_sig.as_deref(), Some("record-1"));
    assert_eq!(window.playback_state, "paused");
    assert_eq!(window.current_frame_index, 3);
    assert_eq!(window.playback_speed, 2.0);
}

#[test]
fn map_control_state_preserves_status_field() {
    let dto = map_control_state(ControlStateSnapshot {
        ctrltype: "prgctrl".to_string(),
        ctrlparam: "2".to_string(),
        ctrlparam_status: Some("ok".to_string()),
    });

    assert_eq!(dto.ctrltype, "prgctrl");
    assert_eq!(dto.ctrlparam, "2");
    assert_eq!(dto.ctrlparam_status.as_deref(), Some("ok"));
}

#[test]
fn map_review_param_snapshot_preserves_speed_and_status() {
    let dto = map_review_param_snapshot(ReviewParamSnapshot {
        step_interval: 1000,
        step_dt: 1.0,
        step_freq: 1.0,
        one_second_sim_step_second: 1.0,
        review_speed: 3.0,
        review_status: "start".to_string(),
    });

    assert_eq!(dto.step_interval, 1000);
    assert_eq!(dto.review_speed, 3.0);
    assert_eq!(dto.review_status, "start");
}

#[test]
fn map_review_range_snapshot_preserves_range_shape() {
    let dto = map_review_range_snapshot(ReviewRangeSnapshot {
        timestamp_min: "1".to_string(),
        timestamp_max: "9".to_string(),
        time_min: "00 00:00:00.000".to_string(),
        time_max: "00 00:00:08.000".to_string(),
        timestamp_review_min: "1".to_string(),
        time_review_min: "00 00:00:00.000".to_string(),
        timestamp_review_max: "9".to_string(),
        time_review_max: "00 00:00:08.000".to_string(),
        timestamp_review_cur: "9".to_string(),
        time_review_cur: "00 00:00:08.000".to_string(),
        simname: "review-1".to_string(),
    });

    assert_eq!(dto.timestamp_review_max, "9");
    assert_eq!(dto.time_review_cur, "00 00:00:08.000");
    assert_eq!(dto.simname, "review-1");
}

#[test]
fn map_agent_query_status_reports_running_agents() {
    let entities = vec![EntityRecord {
        entity_id: "agent-1".to_string(),
        entity_kind: "uav".to_string(),
        payload: json!({
            "agentKey": "uav",
            "sensingMedias": [{
                "sensingMediaId": "sm-1",
                "sensingMediaFieldId": "field-1",
                "sensingMediaFieldKey": "radar",
                "sensingMediaModsig": "101"
            }]
        }),
    }];

    let dto = map_agent_query_status(
        &entities,
        vec!["agent-1".to_string(), "agent-2".to_string()],
    );

    assert_eq!(dto.agents_status.len(), 2);
    assert_eq!(dto.agents_status[0].agent_status, "running");
    assert_eq!(dto.agents_status[0].agents_sening_medias_status.len(), 1);
    assert_eq!(dto.agents_status[1].agent_status, "unrunning");
    assert_eq!(
        dto.agents_status[1].agent_error.as_deref(),
        Some("agent_id_unknown")
    );
}

#[test]
fn map_sensing_query_groups_recent_detection_events() {
    let dto = map_sensing_query(
        &[],
        &[SimulationEventRecord {
            event_id: "evt-1".to_string(),
            event_type: "target_detected".to_string(),
            simid: Some("sim-1".to_string()),
            payload: json!({
                "sourceAgentId": "agent-1",
                "targetId": "target-1",
                "modsig": "200",
                "distance": 12.5
            }),
            timestamp_ms: 1000,
        }],
        vec!["agent-1".to_string()],
    );

    assert_eq!(dto.sensing_infos.len(), 1);
    assert_eq!(dto.sensing_infos[0].modsigaids.len(), 1);
    assert_eq!(dto.sensing_infos[0].modsigaids[0].modsig, "200");
    assert_eq!(
        dto.sensing_infos[0].modsigaids[0].aidinfos[0]["agnt_aid"],
        "target-1"
    );
}

#[test]
fn map_target_query_exposes_handle_lookup_shape() {
    let dto = map_target_query(
        &[EntityRecord {
            entity_id: "target-1".to_string(),
            entity_kind: "target".to_string(),
            payload: json!({
                "iffcode": "red",
                "clusterCodes": ["hostile"]
            }),
        }],
        &[HandleAgentAssignment {
            handle_id: "handle-1".to_string(),
            target_id: "target-1".to_string(),
            handleagents_id: vec!["agent-a".to_string()],
        }],
        vec!["target-1".to_string()],
    );

    assert_eq!(dto.target_infos.len(), 1);
    assert_eq!(
        dto.target_infos[0].targetmodsighandles[0].modsighandle["handling_agnt_ids_hash_key"],
        "handle-1"
    );
}

#[test]
fn map_events_page_query_builds_timeline_style_response() {
    let dto = map_events_page_query(
        EventWindow {
            total_events: 2,
            events: vec![SimulationEventRecord {
                event_id: "evt-1".to_string(),
                event_type: "command_applied".to_string(),
                simid: Some("sim-1".to_string()),
                payload: json!({"agentId": "agent-1"}),
                timestamp_ms: 1000,
            }],
        },
        1,
        10,
    );

    assert_eq!(dto.timelines.len(), 1);
    assert_eq!(dto.timelines[0]["eventId"], "evt-1");
    assert_eq!(dto.timelines[0]["timeEventAgentId"], "agent-1");
}

#[test]
fn map_flight_query_preserves_legacy_field_names() {
    let dto = map_flight_query(
        &[EntityRecord {
            entity_id: "flight-1".to_string(),
            entity_kind: "flight".to_string(),
            payload: json!({
                "target_parkingpoint": "P1",
                "target_runway": "RWY-01",
                "alloc_parkingpoint": "AP1",
                "alloc_runway": "AR1"
            }),
        }],
        vec!["flight-1".to_string()],
    );

    assert_eq!(dto.flight_infos.len(), 1);
    assert_eq!(dto.flight_infos[0].target_parkingpoint, "P1");
    assert_eq!(dto.flight_infos[0].alloc_runway, "AR1");
}

#[test]
fn map_simulation_range_snapshot_preserves_cursor_fields() {
    let dto = map_simulation_range_snapshot(SimulationRangeSnapshot {
        timestamp_min: "1".to_string(),
        timestamp_max: "9".to_string(),
        timestamp_cur: "9".to_string(),
        time_min: "00 00:00:00.000".to_string(),
        time_max: "00 00:00:08.000".to_string(),
        time_cur: "00 00:00:08.000".to_string(),
        simname: "sim-1".to_string(),
    });

    assert_eq!(dto.timestamp_cur, "9");
    assert_eq!(dto.time_cur, "00 00:00:08.000");
}

#[test]
fn map_flight_review_query_preserves_extended_fields() {
    let dto = map_flight_review_query(
        &[EntityRecord {
            entity_id: "flight-2".to_string(),
            entity_kind: "flight".to_string(),
            payload: json!({
                "date": "2026-04-27",
                "planeNum": "B-001",
                "terminal": "T1"
            }),
        }],
        vec!["flight-2".to_string()],
    );

    assert_eq!(dto.flight_infos.len(), 1);
    assert_eq!(dto.flight_infos[0].date, "2026-04-27");
    assert_eq!(dto.flight_infos[0].plane_num, "B-001");
    assert_eq!(dto.flight_infos[0].terminal, "T1");
}

#[test]
fn map_agent_formations_query_uses_formation_membership() {
    let dto = map_agent_formations_query(
        &[FormationSnapshot {
            formation_sig: "sig-1".to_string(),
            formation_code: "code-1".to_string(),
            formation_name: "Formation One".to_string(),
            formation_name_i18n: String::new(),
            formation_pattern: 1,
            formation_pattern_params: "{}".to_string(),
            formation_members: vec![FormationMemberSnapshot {
                agent_id: "agent-1".to_string(),
                agent_offsetx: 1.0,
                agent_offsety: 2.0,
                agent_offsetz: 3.0,
                is_main_root: true,
                member_level_path: "/0".to_string(),
                member_index: 0,
            }],
        }],
        vec!["agent-1".to_string()],
    );

    assert_eq!(dto.agentsformations.len(), 1);
    assert_eq!(dto.agentsformations[0].formation.formation_sig, "sig-1");
}

#[test]
fn map_formations_agents_query_supports_sig_and_code_lookup() {
    let formations = vec![FormationSnapshot {
        formation_sig: "sig-1".to_string(),
        formation_code: "code-1".to_string(),
        formation_name: String::new(),
        formation_name_i18n: String::new(),
        formation_pattern: 0,
        formation_pattern_params: String::new(),
        formation_members: vec![FormationMemberSnapshot {
            agent_id: "agent-9".to_string(),
            ..FormationMemberSnapshot::default()
        }],
    }];

    let dto = map_formations_agents_query(
        &formations,
        vec![
            FormationQueryItemDto {
                formationqueryinfo: "sig-1".to_string(),
                formationquerytype: "sig".to_string(),
            },
            FormationQueryItemDto {
                formationqueryinfo: "code-1".to_string(),
                formationquerytype: "code".to_string(),
            },
        ],
    );

    assert_eq!(dto.formationsagents.len(), 2);
    assert_eq!(dto.formationsagents[0].agents, vec!["agent-9".to_string()]);
    assert_eq!(dto.formationsagents[1].agents, vec!["agent-9".to_string()]);
}

#[test]
fn map_edge_infos_projects_nodes_and_recent_links() {
    let dto = map_edge_infos(
        &[EntityRecord {
            entity_id: "agent-1".to_string(),
            entity_kind: "uav".to_string(),
            payload: json!({"useIb": true}),
        }],
        &[SimulationEventRecord {
            event_id: "evt-1".to_string(),
            event_type: "target_detected".to_string(),
            simid: None,
            payload: json!({
                "sourceAgentId": "agent-1",
                "targetId": "target-1"
            }),
            timestamp_ms: 1000,
        }],
        &[],
    );

    assert_eq!(dto.nodes.len(), 1);
    assert!(dto.nodes[0].node_can_relay);
    assert_eq!(dto.edges.len(), 1);
    assert_eq!(dto.edges[0].n1, "agent-1");
}

#[test]
fn map_edge_info_queries_support_neighbors_reachables_and_paths() {
    let edge_infos = map_edge_infos(
        &[
            EntityRecord {
                entity_id: "agent-1".to_string(),
                entity_kind: "uav".to_string(),
                payload: json!({}),
            },
            EntityRecord {
                entity_id: "agent-2".to_string(),
                entity_kind: "uav".to_string(),
                payload: json!({}),
            },
            EntityRecord {
                entity_id: "agent-3".to_string(),
                entity_kind: "uav".to_string(),
                payload: json!({}),
            },
        ],
        &[
            SimulationEventRecord {
                event_id: "evt-1".to_string(),
                event_type: "target_detected".to_string(),
                simid: None,
                payload: json!({"sourceAgentId": "agent-1", "targetId": "agent-2"}),
                timestamp_ms: 1000,
            },
            SimulationEventRecord {
                event_id: "evt-2".to_string(),
                event_type: "target_detected".to_string(),
                simid: None,
                payload: json!({"sourceAgentId": "agent-2", "targetId": "agent-3"}),
                timestamp_ms: 2000,
            },
        ],
        &[],
    );

    let neighbors = map_edge_infos_query(
        &edge_infos,
        "agent-2".to_string(),
        "neighbors_src_dst".to_string(),
    );
    assert_eq!(
        neighbors.results,
        vec!["agent-1".to_string(), "agent-3".to_string()]
    );

    let reachable =
        map_edge_infos_query(&edge_infos, "agent-1".to_string(), "reachables".to_string());
    assert_eq!(
        reachable.results,
        vec!["agent-2".to_string(), "agent-3".to_string()]
    );

    let path = map_edge_infos_path_query(&edge_infos, "agent-1".to_string(), "agent-3".to_string());
    assert!(path.success);
    assert_eq!(
        path.path,
        vec![
            "agent-1".to_string(),
            "agent-2".to_string(),
            "agent-3".to_string()
        ]
    );
}

#[test]
fn map_sensing_media_query_finds_registered_media_and_reports_unknown_ids() {
    let dto = map_sensing_media_query(
        &[EntityRecord {
            entity_id: "agent-1".to_string(),
            entity_kind: "sensor".to_string(),
            payload: json!({
                "fldmds": [{
                    "smds": [{
                        "fldid": "sm-1",
                        "fieldKey": "radar",
                        "modsig": "200"
                    }]
                }]
            }),
        }],
        vec!["sm-1".to_string(), "sm-2".to_string()],
    );

    assert_eq!(dto.sening_media_query_ret.len(), 2);
    assert_eq!(dto.sening_media_query_ret[0].agent_id, "agent-1");
    assert_eq!(dto.sening_media_query_ret[0].sensing_media_modsig, "200");
    assert_eq!(
        dto.sening_media_query_ret[1].errorreason,
        "sensingmedia_id_unknown"
    );
}

#[test]
fn map_action_metrics_projects_runtime_activity_summary() {
    let dto = map_action_metrics(
        RuntimeSnapshot {
            status: "running".to_string(),
            runtime_action_agent_count: 2,
            scene_configured: true,
            ..RuntimeSnapshot::default()
        },
        &[
            SimulationEventRecord {
                event_id: "evt-1".to_string(),
                event_type: "poi_command_applied".to_string(),
                simid: None,
                payload: json!({}),
                timestamp_ms: 1000,
            },
            SimulationEventRecord {
                event_id: "evt-2".to_string(),
                event_type: "agent_operate_applied".to_string(),
                simid: None,
                payload: json!({}),
                timestamp_ms: 2000,
            },
        ],
    );

    assert_eq!(dto.action_input_total, 2);
    assert_eq!(dto.action_cached_latest_agents, 2);
    assert!(dto.process_ctrl_busy);
    assert!(dto.env_service_connected);
}

#[test]
fn map_agent_sensingmedia_info_preserves_sensor_geometry() {
    let dto = map_agent_sensingmedia_info(AgentSensingMediaInfoSnapshot {
        agent_id: "agent-1".to_string(),
        sensingmedia_id: "sm-1".to_string(),
        request_code: 1,
        request_res: 6,
        sensor_center_lng: 113.2,
        sensor_center_lat: 23.1,
        sensor_center_hgt: 500.0,
        sensor_center_ref: 1,
        sensor_pitch: 15.0,
        sensor_azimuth: 30.0,
        res: 6,
        coordinate_freqs: vec![AgentSensingCoordinateSnapshot {
            lng: 113.21,
            lat: 23.11,
            hgt: 500.0,
            ref_id: 1,
            loss: 0.0,
            gain: 0.0,
            powergained: 0.0,
        }],
    });

    assert_eq!(dto.sensor_pitch, 15.0);
    assert_eq!(dto.coordinate_freqs.len(), 1);
    assert_eq!(dto.coordinate_freqs[0].ref_id, 1);
}

#[test]
fn map_check_route_path_echoes_routes_and_builds_points() {
    let dto = map_check_route_path(GeoDataDto {
        r#type: "FeatureCollection".to_string(),
        resolution: Some(4),
        features: vec![GeoLineFeatureDto {
            r#type: "Feature".to_string(),
            properties: Some(GeoLinePropertiesDto {
                agentrouteid: Some(crate::dto::GeoAgentRouteIdDto {
                    agentid: "agent-1".to_string(),
                    routeid: Some(7),
                }),
                color: Some("#ff0000".to_string()),
                heightlimitdown: Some(100.0),
                heightlimitup: Some(200.0),
                extra: Default::default(),
            }),
            geometry: GeoLineGeometryDto {
                r#type: "LineString".to_string(),
                coordinates: vec![vec![113.2, 23.1], vec![113.3, 23.2]],
            },
        }],
        record_sig: None,
    });

    assert_eq!(dto.routes.features.len(), 1);
    assert_eq!(dto.points.features.len(), 2);
    assert_eq!(dto.routes.features[0].properties.agentrouteid.routeid, 7);
}

#[test]
fn script_check_returns_errors_for_empty_script() {
    let action = map_action_script_check(ActionScriptDto {
        axn_script: Vec::new(),
    });
    assert!(!action.checkstatus);

    let ooda = map_ooda_script_check(OodaScriptDto {
        script_id: String::new(),
        script_lang: Some(1),
        ooda_version: Some(1),
        ooda_activated: Some(true),
        ooda_usage_filter: Some(0),
        ooda_script: vec!["if (x > 0) {".to_string()],
    });
    assert!(!ooda.checkstatus);
    assert!(ooda.errors.iter().any(|item| item.contains("scriptId")));
}

#[test]
fn map_formations_query_returns_selected_formations() {
    let dto = map_formations_query(
        &[FormationSnapshot {
            formation_sig: "sig-1".to_string(),
            formation_code: "code-1".to_string(),
            formation_name: "formation".to_string(),
            formation_name_i18n: String::new(),
            formation_pattern: 1,
            formation_pattern_params: "{}".to_string(),
            formation_members: Vec::new(),
        }],
        vec![FormationQueryItemDto {
            formationqueryinfo: "sig-1".to_string(),
            formationquerytype: "sig".to_string(),
        }],
    );

    assert_eq!(dto.formations.len(), 1);
    assert_eq!(dto.formations[0].formation_sig, "sig-1");
}

#[test]
fn legacy_loaded_queries_project_runtime_pattern_shape() {
    let patterns = vec![RuntimePatternCommand {
        pattern_sig: "pattern-alpha".to_string(),
        pattern_name: None,
        pattern_name_i18n: None,
        pattern_note: None,
        pattern_agents: vec![RuntimePatternAgentCommand {
            agent_id: "agent-1".to_string(),
            agent_inst_id: Some("inst-1".to_string()),
            agent_entity_id: Some("design-1".to_string()),
            agent_key: Some("uav".to_string()),
            instance_name: None,
            agent_label: Some("UAV-1".to_string()),
            asm_parent_path: Some("agent-root/agent-1".to_string()),
            azimuth: Some(45.0),
            speed0: Some(30.0),
            iffcode: Some("blue".to_string()),
            cluster_codes: vec!["blue".to_string()],
            waypoints_index_active: Some(0),
            ncycles: Some(4),
            waypoints_count: 2,
            payload: json!({
                "waypoints": [{
                    "wpsKeyword": "route0",
                    "wps": [{"wpsCore": [113.2, 23.1, 300.0]}]
                }]
            }),
        }],
        timelines: Vec::new(),
        audit: None,
    }];

    let loaded_instances = map_loaded_instances(&patterns);
    assert_eq!(loaded_instances.agents_id, vec!["agent-1".to_string()]);
    assert_eq!(loaded_instances.pattern_agents.len(), 1);
    assert_eq!(loaded_instances.pattern_agents[0]["agentId"], "agent-1");
    assert_eq!(loaded_instances.pattern_agents[0]["agentLabel"], "UAV-1");
    assert!(loaded_instances.pattern_agents[0]["waypoints"].is_array());

    let pattern_loaded = map_pattern_loaded_instances(&patterns);
    assert_eq!(pattern_loaded.pattern_agents.len(), 1);
    assert_eq!(
        pattern_loaded.pattern_agents[0].pattern_sig,
        "pattern-alpha"
    );
    assert_eq!(
        pattern_loaded.pattern_agents[0].agentitems[0].agent_key,
        "uav"
    );
}

#[test]
fn map_agent_loaded_infos_and_experiment_config_preserve_legacy_shape() {
    let patterns = vec![RuntimePatternCommand {
        pattern_sig: "pattern-alpha".to_string(),
        pattern_name: None,
        pattern_name_i18n: None,
        pattern_note: None,
        pattern_agents: vec![RuntimePatternAgentCommand {
            agent_id: "agent-1".to_string(),
            agent_inst_id: Some("inst-1".to_string()),
            agent_entity_id: Some("design-1".to_string()),
            agent_key: Some("uav".to_string()),
            instance_name: None,
            agent_label: None,
            asm_parent_path: None,
            azimuth: None,
            speed0: None,
            iffcode: None,
            cluster_codes: Vec::new(),
            waypoints_index_active: None,
            ncycles: Some(2),
            waypoints_count: 0,
            payload: json!({"agentId": "agent-1"}),
        }],
        timelines: Vec::new(),
        audit: None,
    }];
    let design_entities = vec![EntityRecord {
        entity_id: "design-1".to_string(),
        entity_kind: "uav".to_string(),
        payload: json!({"agentName": "design-uav"}),
    }];
    let experiment = Some(ExperimentCommand {
        doe_config_sig: "cfg-1".to_string(),
        doe_inst_signature: "sim-1".to_string(),
        operate: "start".to_string(),
    });
    let experiment_config = Some(json!({"sceneId": "scene-1"}));

    let loaded_infos = map_agent_loaded_infos(
        experiment,
        experiment_config.clone(),
        &patterns,
        &design_entities,
    );
    assert_eq!(loaded_infos.doe_config_sig, "cfg-1");
    assert_eq!(loaded_infos.loadedagents.len(), 1);
    assert_eq!(
        loaded_infos.loadedagents[0].agent_data["agentName"],
        "design-uav"
    );
    assert_eq!(loaded_infos.experiment_config["sceneId"], "scene-1");

    let loaded_configs = map_loaded_experiment_configs(experiment_config);
    assert_eq!(loaded_configs.experiment_configs.len(), 1);
}

#[test]
fn map_attach_agents_and_legacy_runtime_misc_queries_work() {
    let entities = vec![
        EntityRecord {
            entity_id: "parent-1".to_string(),
            entity_kind: "carrier".to_string(),
            payload: json!({
                "agentName": "Parent",
                "agentDesc": "root carrier",
                "subagents": [{
                    "agentId": "child-1",
                    "relationType": "child_attach"
                }]
            }),
        },
        EntityRecord {
            entity_id: "child-1".to_string(),
            entity_kind: "uav".to_string(),
            payload: json!({
                "agentName": "Child",
                "agentDesc": "escort"
            }),
        },
    ];

    let attach = map_attach_agents(&entities);
    assert_eq!(attach.attachagents.len(), 1);
    assert_eq!(attach.attachagents[0].parentagent_id, "parent-1");
    assert_eq!(
        attach.attachagents[0].attachchilds[0].childagent_id,
        "child-1"
    );

    let running_speed = map_running_speed_snapshot(2.5, "2.5".to_string(), "prgctrl".to_string());
    assert_eq!(running_speed.speed, 2.5);
    assert_eq!(running_speed.ctrlparam, "2.5");

    let events_num = map_events_num(17);
    assert_eq!(events_num.num, 17);

    let script_version = map_script_version(2);
    assert_eq!(script_version.version_code, 2);
}
