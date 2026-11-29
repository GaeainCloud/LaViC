use std::collections::{BTreeMap, BTreeSet, VecDeque};

use gaeactor_core::{
    AgentPatternStatus, AgentRuntimeState, AgentSensingMediaInfoSnapshot, ControlStateSnapshot,
    EventWindow, ExperimentCommand, FormationSnapshot, HandleAgentAssignment, ReplayFrameRecord,
    ReplayWindow, ReviewParamSnapshot, ReviewRangeSnapshot, RuntimePatternCommand,
    RuntimeQueryCommand, RuntimeSnapshot, SceneSnapshot, SimulationEventRecord,
    SimulationRangeSnapshot, UnitPolicySnapshot,
};
use gaeactor_entity::EntityRecord;
use serde_json::{Map, Value, json};

use crate::dto::{
    ActionScriptDto, ActionScriptEchoDto, ActionScriptReturnDto, AgentActionMetricsDto,
    AgentAttachInfoDto, AgentAttachParentInfoDto, AgentAttachParentInfosDto, AgentFormationItemDto,
    AgentFormationsDto, AgentPatternStatusDto, AgentQueryStatusDto, AgentRuntimeDto,
    AgentRuntimeQueryDto, AgentSensingMediaStatusDto, AgentSensingmediaReturnDto, AgentStatusDto,
    AgentsLoadedInfoDto, AgentsLoadedInfosDto, AgentsLoadedInstancesDto, AttachAgentDto,
    AttachAgentsDto, ChildAgentDto, CoordinateFreqDto, EdgeInfosDto, EdgeInfosEdgeDto,
    EdgeInfosEdgeParamDto, EdgeInfosNodeDto, EdgeInfosPathQueryReturnDto, EdgeInfosQueryReturnDto,
    EventWindowDto, EventsNumDto, EventsPageQueryReturnDto, FlightInfoDto, FlightQueryReturnDto,
    FlightReviewInfoDto, FlightReviewQueryReturnDto, FormationAgentsItemDto,
    FormationAgentsQueryReturnDto, FormationItemDto, FormationMemberDto, FormationQueryItemDto,
    FormationsListDto, GeoDataDto, GeoJsonAgentRouteIdDto, GeoJsonLineFeatureDto,
    GeoJsonLineGeometryDto, GeoJsonLinePropertiesDto, GeoJsonPointFeatureDto,
    GeoJsonPointGeometryDto, GeoJsonPointPropertiesDto, GeoJsonPointsDto, GeoJsonReturnDto,
    GeoJsonRoutesDto, LoadedExperimentConfigsDto, OodaScriptDto, OodaScriptEchoDto,
    OodaScriptReturnDto, PatternAgentsItemDto, PatternAgentsLoadedInstancesDto,
    PatternAgentsLoadedInstancesItemDto, ReplayFrameDto, ReplayWindowDto, RunningSpeedDto,
    RuntimeSnapshotDto, SceneDefinitionDto, ScriptContentResponseDto, ScriptVersionDto,
    SeningMediaQueryItemReturnDto, SeningMediaQueryStatusReturnDto, SensingInfoDto,
    SensingInfosDto, SensingModsigDto, SimparamDto, SimulationCtrlReturnDto, SimulationEventDto,
    SimulationRangeDto, SimulationReviewRangeDto, TargetInfoDto, TargetInfosDto,
    TargetModsigInfoDto, UnitPolicyDto,
};

pub fn map_runtime_query(dto: AgentRuntimeQueryDto) -> RuntimeQueryCommand {
    RuntimeQueryCommand {
        agent_runtime_ids: dto.agent_runtime_ids,
    }
}

pub fn map_runtime_status(status: AgentPatternStatus) -> AgentPatternStatusDto {
    AgentPatternStatusDto {
        agent_runtime: status
            .agent_runtime
            .into_iter()
            .map(map_agent_runtime_state)
            .collect(),
        socket_url: status.socket_url,
    }
}

pub fn map_runtime_snapshot(snapshot: RuntimeSnapshot) -> RuntimeSnapshotDto {
    RuntimeSnapshotDto {
        status: snapshot.status,
        simid: snapshot.simid,
        agent_count: snapshot.agent_count,
        runtime_agent_count: snapshot.runtime_agent_count,
        runtime_pattern_count: snapshot.runtime_pattern_count,
        timeline_count: snapshot.timeline_count,
        event_count: snapshot.event_count,
        transmission_count: snapshot.transmission_count,
        replay_frame_count: snapshot.replay_frame_count,
        entity_kinds: snapshot.entity_kinds,
        runtime_entity_kinds: snapshot.runtime_entity_kinds,
        plugin_template_count: snapshot.plugin_template_count,
        runtime_plugin_agent_count: snapshot.runtime_plugin_agent_count,
        runtime_plugin_binding_count: snapshot.runtime_plugin_binding_count,
        runtime_plugin_state_count: snapshot.runtime_plugin_state_count,
        action_template_count: snapshot.action_template_count,
        runtime_action_agent_count: snapshot.runtime_action_agent_count,
        available_plugin_count: snapshot.available_plugin_count,
        available_plugin_kinds: snapshot.available_plugin_kinds,
        review_session_loaded: snapshot.review_session_loaded,
        scene_configured: snapshot.scene_configured,
        scene_definition: snapshot.scene_definition.map(map_scene_snapshot),
        unit_policy: snapshot.unit_policy.map(map_unit_policy_snapshot),
        has_experiment_config: snapshot.has_experiment_config,
        script_debug_enabled: snapshot.script_debug_enabled,
        script_debug_agent_id: snapshot.script_debug_agent_id,
        script_coverage: serde_json::to_value(snapshot.script_coverage)
            .expect("script coverage snapshot should serialize"),
    }
}

pub fn map_event_window(window: EventWindow) -> EventWindowDto {
    EventWindowDto {
        total_events: window.total_events,
        events: window
            .events
            .into_iter()
            .map(map_simulation_event)
            .collect(),
    }
}

pub fn map_replay_window(window: ReplayWindow) -> ReplayWindowDto {
    ReplayWindowDto {
        total_frames: window.total_frames,
        frames: window.frames.into_iter().map(map_replay_frame).collect(),
        review_session_loaded: window.review_session_loaded,
        loaded_review_bytes: window.loaded_review_bytes,
        control_count: window.control_count,
        record_sig: window.record_sig,
        last_ctrltype: window.last_ctrltype,
        last_ctrlparam: window.last_ctrlparam,
        playback_state: window.playback_state,
        current_frame_index: window.current_frame_index,
        playback_speed: window.playback_speed,
    }
}

pub fn map_control_state(snapshot: ControlStateSnapshot) -> SimulationCtrlReturnDto {
    SimulationCtrlReturnDto {
        ctrltype: snapshot.ctrltype,
        ctrlparam: snapshot.ctrlparam,
        ctrlparam_status: snapshot.ctrlparam_status,
    }
}

pub fn map_review_param_snapshot(snapshot: ReviewParamSnapshot) -> SimparamDto {
    SimparamDto {
        step_interval: snapshot.step_interval,
        step_dt: snapshot.step_dt,
        step_freq: snapshot.step_freq,
        one_second_sim_step_second: snapshot.one_second_sim_step_second,
        review_speed: snapshot.review_speed,
        review_status: snapshot.review_status,
    }
}

pub fn map_review_range_snapshot(snapshot: ReviewRangeSnapshot) -> SimulationReviewRangeDto {
    SimulationReviewRangeDto {
        timestamp_min: snapshot.timestamp_min,
        timestamp_max: snapshot.timestamp_max,
        time_min: snapshot.time_min,
        time_max: snapshot.time_max,
        timestamp_review_min: snapshot.timestamp_review_min,
        time_review_min: snapshot.time_review_min,
        timestamp_review_max: snapshot.timestamp_review_max,
        time_review_max: snapshot.time_review_max,
        timestamp_review_cur: snapshot.timestamp_review_cur,
        time_review_cur: snapshot.time_review_cur,
        simname: snapshot.simname,
    }
}

pub fn map_simulation_range_snapshot(snapshot: SimulationRangeSnapshot) -> SimulationRangeDto {
    SimulationRangeDto {
        timestamp_min: snapshot.timestamp_min,
        timestamp_max: snapshot.timestamp_max,
        timestamp_cur: snapshot.timestamp_cur,
        time_min: snapshot.time_min,
        time_max: snapshot.time_max,
        time_cur: snapshot.time_cur,
        simname: snapshot.simname,
    }
}

pub fn map_agent_query_status(
    runtime_entities: &[EntityRecord],
    agent_ids: Vec<String>,
) -> AgentQueryStatusDto {
    AgentQueryStatusDto {
        agents_status: agent_ids
            .into_iter()
            .map(|agent_id| {
                if let Some(entity) = find_entity(runtime_entities, &agent_id) {
                    AgentStatusDto {
                        agent_id,
                        agent_key: extract_string(
                            &entity.payload,
                            &["agentKey", "agentkey", "agentType", "agent_type"],
                        )
                        .unwrap_or_else(|| entity.entity_kind.clone()),
                        agent_status: "running".to_string(),
                        agent_error: None,
                        agents_sening_medias_status: extract_sensing_media_statuses(
                            &entity.payload,
                        ),
                    }
                } else {
                    AgentStatusDto {
                        agent_id,
                        agent_key: String::new(),
                        agent_status: "unrunning".to_string(),
                        agent_error: Some("agent_id_unknown".to_string()),
                        agents_sening_medias_status: Vec::new(),
                    }
                }
            })
            .collect(),
    }
}

pub fn map_sensing_query(
    entities: &[EntityRecord],
    events: &[SimulationEventRecord],
    agent_ids: Vec<String>,
) -> SensingInfosDto {
    SensingInfosDto {
        sensing_infos: agent_ids
            .into_iter()
            .map(|agent_id| {
                let mut grouped = collect_sensing_events(events, &agent_id);

                if grouped.is_empty() {
                    if let Some(entity) = find_entity(entities, &agent_id) {
                        grouped = collect_sensing_payloads(&entity.payload, &agent_id);
                    }
                }

                SensingInfoDto {
                    bid: agent_id.clone(),
                    modsigaids: grouped
                        .into_iter()
                        .map(|(modsig, aidinfos)| SensingModsigDto {
                            bidmodsighkey: format!("{agent_id}:{modsig}"),
                            modsig,
                            aidinfos,
                        })
                        .collect(),
                }
            })
            .collect(),
    }
}

pub fn map_attach_query(
    entities: &[EntityRecord],
    agent_ids: Vec<String>,
    agent_labels: Vec<String>,
) -> AgentAttachParentInfosDto {
    AgentAttachParentInfosDto {
        parentagentattachinfos: agent_ids
            .into_iter()
            .map(|agent_id| {
                let relations = find_entity(entities, &agent_id)
                    .map(|entity| extract_attach_relations(&entity.payload))
                    .unwrap_or_default();

                let agentattachinfos = if agent_labels.is_empty() {
                    vec![AgentAttachInfoDto {
                        agentlabel: String::new(),
                        attachagentids: relations.into_iter().map(|(_, id)| id).collect(),
                    }]
                } else {
                    agent_labels
                        .iter()
                        .map(|label| AgentAttachInfoDto {
                            agentlabel: label.clone(),
                            attachagentids: relations
                                .iter()
                                .filter_map(|relation: &(String, String)| {
                                    if relation.0.contains(label) {
                                        Some(relation.1.clone())
                                    } else {
                                        None
                                    }
                                })
                                .collect(),
                        })
                        .collect()
                };

                AgentAttachParentInfoDto {
                    parentagentid: agent_id,
                    agentattachinfos,
                }
            })
            .collect(),
    }
}

pub fn map_target_query(
    entities: &[EntityRecord],
    assignments: &[HandleAgentAssignment],
    target_ids: Vec<String>,
) -> TargetInfosDto {
    TargetInfosDto {
        target_infos: target_ids
            .into_iter()
            .map(|target_id| {
                let entity = find_entity(entities, &target_id);
                let mut targetmodsighandles = assignments
                    .iter()
                    .filter(|assignment| assignment.target_id == target_id)
                    .enumerate()
                    .map(|(index, assignment)| {
                        let modsigid = entity
                            .and_then(|item| {
                                extract_string(
                                    &item.payload,
                                    &["modsigid", "modsig", "sensingMediaModsig"],
                                )
                            })
                            .unwrap_or_else(|| format!("modsig-{}", index + 1));

                        TargetModsigInfoDto {
                            modsigid,
                            modsighandle: json!({
                                "handling_agnt_ids_hash_key": assignment.handle_id,
                                "iffcode": entity.and_then(|item| extract_string(&item.payload, &["iffcode", "iffCode"])),
                                "biffcode": entity.and_then(|item| extract_string(&item.payload, &["biffcode", "biffCode"])),
                                "clusterCodes": entity.map(|item| extract_string_vec(&item.payload, &["clusterCodes", "cluster_codes"])).unwrap_or_default(),
                                "handleagentsId": assignment.handleagents_id,
                                "target_index": target_id,
                            }),
                        }
                    })
                    .collect::<Vec<_>>();

                if targetmodsighandles.is_empty() {
                    targetmodsighandles.push(TargetModsigInfoDto {
                        modsigid: "modsig-1".to_string(),
                        modsighandle: json!({
                            "handling_agnt_ids_hash_key": format!("handle-{target_id}"),
                            "iffcode": entity.and_then(|item| extract_string(&item.payload, &["iffcode", "iffCode"])),
                            "biffcode": entity.and_then(|item| extract_string(&item.payload, &["biffcode", "biffCode"])),
                            "clusterCodes": entity.map(|item| extract_string_vec(&item.payload, &["clusterCodes", "cluster_codes"])).unwrap_or_default(),
                            "handleagentsId": Vec::<String>::new(),
                            "target_index": target_id,
                        }),
                    });
                }

                TargetInfoDto {
                    target_id,
                    targetmodsighandles,
                }
            })
            .collect(),
    }
}

pub fn map_events_page_query(
    window: EventWindow,
    page_num: usize,
    page_size: usize,
) -> EventsPageQueryReturnDto {
    let page_num = page_num.max(1);
    let page_size = page_size.max(1);
    let skip_from_end = (page_num - 1).saturating_mul(page_size);
    let end = window.events.len().saturating_sub(skip_from_end);
    let start = end.saturating_sub(page_size);

    EventsPageQueryReturnDto {
        timelines: window.events[start..end]
            .iter()
            .map(|event| {
                let time_event_agent_id = extract_string(
                    &event.payload,
                    &["timeEventAgentId", "agentId", "sourceAgentId", "targetId"],
                );
                json!({
                    "eventId": event.event_id,
                    "eventName": event.event_type,
                    "simTime": event.timestamp_ms as f64 / 1000.0,
                    "timeEventAgentId": time_event_agent_id,
                    "timeEventAgentInfo": event.payload,
                    "timeEvents": [event.payload],
                })
            })
            .collect(),
    }
}

pub fn map_flight_query(
    entities: &[EntityRecord],
    flight_ids: Vec<String>,
) -> FlightQueryReturnDto {
    FlightQueryReturnDto {
        flight_infos: flight_ids
            .into_iter()
            .map(|flight_id| {
                let entity = find_entity(entities, &flight_id).or_else(|| {
                    entities.iter().find(|candidate| {
                        extract_string(&candidate.payload, &["flightid", "flightId"]).as_deref()
                            == Some(flight_id.as_str())
                    })
                });

                FlightInfoDto {
                    flightid: flight_id,
                    target_parkingpoint: entity
                        .and_then(|item| {
                            extract_string(
                                &item.payload,
                                &["target_parkingpoint", "targetParkingPoint"],
                            )
                        })
                        .unwrap_or_default(),
                    target_runway: entity
                        .and_then(|item| {
                            extract_string(&item.payload, &["target_runway", "targetRunway"])
                        })
                        .unwrap_or_default(),
                    alloc_parkingpoint: entity
                        .and_then(|item| {
                            extract_string(
                                &item.payload,
                                &["alloc_parkingpoint", "allocParkingPoint"],
                            )
                        })
                        .unwrap_or_default(),
                    alloc_runway: entity
                        .and_then(|item| {
                            extract_string(&item.payload, &["alloc_runway", "allocRunway"])
                        })
                        .unwrap_or_default(),
                }
            })
            .collect(),
    }
}

pub fn map_flight_review_query(
    entities: &[EntityRecord],
    flight_ids: Vec<String>,
) -> FlightReviewQueryReturnDto {
    FlightReviewQueryReturnDto {
        flight_infos: flight_ids
            .into_iter()
            .map(|flight_id| {
                let entity = find_entity(entities, &flight_id).or_else(|| {
                    entities.iter().find(|candidate| {
                        extract_string(&candidate.payload, &["flightid", "flightId"]).as_deref()
                            == Some(flight_id.as_str())
                    })
                });

                FlightReviewInfoDto {
                    flightid: flight_id,
                    target_parkingpoint: extract_entity_string(
                        entity,
                        &["target_parkingpoint", "targetParkingPoint"],
                    ),
                    target_runway: extract_entity_string(
                        entity,
                        &["target_runway", "targetRunway"],
                    ),
                    alloc_parkingpoint: extract_entity_string(
                        entity,
                        &["alloc_parkingpoint", "allocParkingPoint"],
                    ),
                    alloc_runway: extract_entity_string(entity, &["alloc_runway", "allocRunway"]),
                    date: extract_entity_string(entity, &["date", "m_Date"]),
                    filght_number: extract_entity_string(
                        entity,
                        &["filghtNumber", "flightNumber", "m_FilghtNumber"],
                    ),
                    dep_arr_flag: extract_entity_string(entity, &["depArrFlag", "m_DepArrFlag"]),
                    plane_num: extract_entity_string(entity, &["planeNum", "m_PlaneNum"]),
                    plane_type: extract_entity_string(entity, &["planeType", "m_PlaneType"]),
                    flight_class: extract_entity_string(entity, &["flightClass", "m_FlightClass"]),
                    flight_leg: extract_entity_string(entity, &["flightLeg", "m_FlightLeg"]),
                    flight_start_place: extract_entity_string(
                        entity,
                        &["flightStartPlace", "m_FlightStartPlace"],
                    ),
                    flight_end_place: extract_entity_string(
                        entity,
                        &["flightEndPlace", "m_FlightEndPlace"],
                    ),
                    plan_date_time_take_off: extract_entity_string(
                        entity,
                        &["planDateTimeTakeOff", "m_PlanDateTimeTakeOff"],
                    ),
                    plan_date_time_landing: extract_entity_string(
                        entity,
                        &["planDateTimeLanding", "m_PlanDateTimeLanding"],
                    ),
                    seat: extract_entity_string(entity, &["seat", "m_Seat"]),
                    terminal: extract_entity_string(entity, &["terminal", "m_Terminal"]),
                    runway: extract_entity_string(entity, &["runway", "m_Runway"]),
                }
            })
            .collect(),
    }
}

pub fn map_formations_query(
    formations: &[FormationSnapshot],
    queries: Vec<FormationQueryItemDto>,
) -> FormationsListDto {
    let formations = if queries.is_empty() {
        formations.iter().map(map_formation).collect()
    } else {
        queries
            .iter()
            .filter_map(|query| find_formation(formations, query))
            .map(map_formation)
            .collect()
    };

    FormationsListDto { formations }
}

pub fn map_agent_formations_query(
    formations: &[FormationSnapshot],
    agent_ids: Vec<String>,
) -> AgentFormationsDto {
    AgentFormationsDto {
        agentsformations: agent_ids
            .into_iter()
            .filter_map(|agent_id| {
                find_formation_for_agent(formations, &agent_id).map(|formation| {
                    AgentFormationItemDto {
                        agentid: agent_id,
                        formation: map_formation(formation),
                    }
                })
            })
            .collect(),
    }
}

pub fn map_formations_agents_query(
    formations: &[FormationSnapshot],
    queries: Vec<FormationQueryItemDto>,
) -> FormationAgentsQueryReturnDto {
    FormationAgentsQueryReturnDto {
        formationsagents: queries
            .into_iter()
            .map(|query| {
                let agents = find_formation(formations, &query)
                    .map(|formation| {
                        formation
                            .formation_members
                            .iter()
                            .map(|member| member.agent_id.clone())
                            .collect()
                    })
                    .unwrap_or_default();

                FormationAgentsItemDto {
                    formationqueryinfo: query.formationqueryinfo,
                    formationquerytype: query.formationquerytype,
                    agents,
                }
            })
            .collect(),
    }
}

pub fn map_edge_infos(
    entities: &[EntityRecord],
    events: &[SimulationEventRecord],
    assignments: &[HandleAgentAssignment],
) -> EdgeInfosDto {
    let mut nodes = BTreeMap::new();
    for entity in entities {
        nodes.insert(
            entity.entity_id.clone(),
            EdgeInfosNodeDto {
                node_sig: entity.entity_id.clone(),
                node_can_relay: extract_bool(
                    &entity.payload,
                    &["useIb", "nodeCanRelay", "relayable"],
                )
                .unwrap_or_else(|| entity.payload.get("clusterComms").is_some()),
            },
        );
    }

    let mut edge_map = BTreeMap::new();
    for event in events {
        let Some(source_id) = extract_string(
            &event.payload,
            &["sourceAgentId", "agentId", "agnt_bid", "bid"],
        ) else {
            continue;
        };
        let Some(target_id) = extract_string(
            &event.payload,
            &["targetId", "agnt_aid", "aid", "target_id"],
        ) else {
            continue;
        };

        edge_map
            .entry((source_id.clone(), target_id.clone()))
            .or_insert_with(|| EdgeInfosEdgeDto {
                n1: source_id,
                n2: target_id,
                link_status: 1,
                positive: empty_edge_params(),
                negative: empty_edge_params(),
            });
    }

    for assignment in assignments {
        for handle_agent in &assignment.handleagents_id {
            edge_map
                .entry((handle_agent.clone(), assignment.target_id.clone()))
                .or_insert_with(|| EdgeInfosEdgeDto {
                    n1: handle_agent.clone(),
                    n2: assignment.target_id.clone(),
                    link_status: 1,
                    positive: empty_edge_params(),
                    negative: empty_edge_params(),
                });
        }
    }

    EdgeInfosDto {
        nodes: nodes.into_values().collect(),
        edges: edge_map.into_values().collect(),
    }
}

pub fn map_edge_infos_query(
    edge_infos: &EdgeInfosDto,
    agentstart: String,
    querytype: String,
) -> EdgeInfosQueryReturnDto {
    let graph = build_edge_graph(edge_infos);
    let reverse_graph = build_reverse_edge_graph(edge_infos);
    let results = match querytype.as_str() {
        "neighbors_src" => graph.get(&agentstart).cloned().unwrap_or_default(),
        "neighbors_dst" => reverse_graph.get(&agentstart).cloned().unwrap_or_default(),
        "neighbors_src_dst" => {
            let mut neighbors = BTreeSet::new();
            if let Some(items) = graph.get(&agentstart) {
                neighbors.extend(items.iter().cloned());
            }
            if let Some(items) = reverse_graph.get(&agentstart) {
                neighbors.extend(items.iter().cloned());
            }
            neighbors.into_iter().collect()
        }
        "reachables" => collect_reachable_nodes(&graph, &agentstart),
        _ => Vec::new(),
    };

    EdgeInfosQueryReturnDto {
        agentstart,
        querytype,
        results,
    }
}

pub fn map_edge_infos_path_query(
    edge_infos: &EdgeInfosDto,
    agentstart: String,
    agentend: String,
) -> EdgeInfosPathQueryReturnDto {
    let graph = build_edge_graph(edge_infos);
    let path = bfs_path(&graph, &agentstart, &agentend);

    match path {
        Some(path) => EdgeInfosPathQueryReturnDto {
            agentstart,
            agentend,
            success: true,
            error_message: String::new(),
            result: path.len().saturating_sub(1) as f64,
            path,
        },
        None => EdgeInfosPathQueryReturnDto {
            agentstart,
            agentend,
            success: false,
            error_message: "path_not_found".to_string(),
            result: 0.0,
            path: Vec::new(),
        },
    }
}

pub fn map_sensing_media_query(
    entities: &[EntityRecord],
    sensing_media_ids: Vec<String>,
) -> SeningMediaQueryStatusReturnDto {
    SeningMediaQueryStatusReturnDto {
        sening_media_query_ret: sensing_media_ids
            .into_iter()
            .map(|sensing_media_id| {
                let found = entities.iter().find_map(|entity| {
                    find_sensing_media_item(&entity.payload, &sensing_media_id).map(|item| {
                        (
                            entity.entity_id.clone(),
                            extract_string(item, &["fieldId", "fldid", "sensingMediaFieldId"])
                                .unwrap_or_default(),
                            extract_string(
                                item,
                                &["fieldKey", "sensingMediaFieldKey", "seningMediaFieldKey"],
                            )
                            .unwrap_or_default(),
                            extract_string(
                                item,
                                &["modsig", "sensingMediaModsig", "seningMediaModsig"],
                            )
                            .unwrap_or_else(|| sensing_media_id.clone()),
                        )
                    })
                });

                match found {
                    Some((agent_id, field_id, field_key, modsig)) => {
                        SeningMediaQueryItemReturnDto {
                            sening_media_id: sensing_media_id,
                            agent_id,
                            sensing_media_field_id: field_id,
                            sensing_media_field_key: field_key,
                            sensing_media_modsig: modsig,
                            errorreason: String::new(),
                        }
                    }
                    None => SeningMediaQueryItemReturnDto {
                        sening_media_id: sensing_media_id,
                        agent_id: String::new(),
                        sensing_media_field_id: String::new(),
                        sensing_media_field_key: String::new(),
                        sensing_media_modsig: String::new(),
                        errorreason: "sensingmedia_id_unknown".to_string(),
                    },
                }
            })
            .collect(),
    }
}

pub fn map_action_metrics(
    snapshot: RuntimeSnapshot,
    events: &[SimulationEventRecord],
) -> AgentActionMetricsDto {
    let action_events = events
        .iter()
        .filter(|event| {
            matches!(
                event.event_type.as_str(),
                "poi_command_applied" | "agent_operate_applied"
            )
        })
        .collect::<Vec<_>>();
    let first_ts = events
        .first()
        .map(|event| event.timestamp_ms)
        .unwrap_or_default();
    let last_ts = events
        .last()
        .map(|event| event.timestamp_ms)
        .unwrap_or_default();
    let service_uptime_ms = last_ts.saturating_sub(first_ts);
    let last_action_ts = action_events
        .last()
        .map(|event| event.timestamp_ms)
        .unwrap_or(last_ts);
    let action_input_total = action_events.len() as i64;
    let uptime_seconds = (service_uptime_ms as f64 / 1000.0).max(1.0);
    let env_connected = snapshot.scene_configured || snapshot.has_experiment_config;

    AgentActionMetricsDto {
        service_uptime_ms: service_uptime_ms as i64,
        action_input_total,
        action_processed_total: action_input_total,
        action_overwrite_total: 0,
        action_estimated_dropped_total: 0,
        action_estimated_inflight_total: 0,
        action_pending_agents: 0,
        action_cached_latest_agents: snapshot.runtime_action_agent_count as i64,
        action_input_avg_hz: action_input_total as f64 / uptime_seconds,
        action_processed_avg_hz: action_input_total as f64 / uptime_seconds,
        action_last_input_age_ms: last_ts.saturating_sub(last_action_ts) as i64,
        action_last_processed_age_ms: last_ts.saturating_sub(last_action_ts) as i64,
        process_ctrl_busy: snapshot.status == "running",
        env_service_connected: env_connected,
        env_overview_ok: env_connected,
        env_error_message: String::new(),
        env_weather_custom_area_count: 0,
        env_building_feature_count: 0,
        env_building_area_count: 0,
    }
}

pub fn map_running_speed_snapshot(
    speed: f64,
    ctrlparam: String,
    ctrltype: String,
) -> RunningSpeedDto {
    RunningSpeedDto {
        speed,
        stepinterval: String::new(),
        ctrlparam,
        ctrltype,
    }
}

pub fn map_events_num(total_events: usize) -> EventsNumDto {
    EventsNumDto {
        num: total_events.min(i32::MAX as usize) as i32,
    }
}

pub fn map_script_content(
    agent_id: String,
    script_type: Option<String>,
    scripts: BTreeMap<String, String>,
) -> ScriptContentResponseDto {
    let filtered_scripts = if let Some(script_type) = script_type.clone() {
        scripts
            .get(&script_type)
            .cloned()
            .map(|content| {
                let mut filtered = BTreeMap::new();
                filtered.insert(script_type, content);
                filtered
            })
            .unwrap_or_default()
    } else {
        scripts
    };
    let script_content = filtered_scripts.values().cloned().collect::<Vec<_>>();

    ScriptContentResponseDto {
        legacy_agent_id: agent_id.clone(),
        agent_id,
        script_id: script_type,
        script_activated: !script_content.is_empty(),
        script_content,
        scripts: filtered_scripts,
    }
}

pub fn map_attach_agents(entities: &[EntityRecord]) -> AttachAgentsDto {
    let attachagents = entities
        .iter()
        .filter_map(|entity| {
            let children = extract_attach_relations(&entity.payload)
                .into_iter()
                .filter_map(|(_, child_id)| {
                    find_entity(entities, &child_id).map(|child| ChildAgentDto {
                        childagent_id: child_id,
                        child_name: extract_string(
                            &child.payload,
                            &["agentName", "name", "agentLabel", "label"],
                        )
                        .unwrap_or_default(),
                        child_desc: extract_string(
                            &child.payload,
                            &["agentDesc", "description", "desc"],
                        )
                        .unwrap_or_default(),
                    })
                })
                .collect::<Vec<_>>();

            if children.is_empty() {
                return None;
            }

            Some(AttachAgentDto {
                parentagent_id: entity.entity_id.clone(),
                parent_name: extract_string(
                    &entity.payload,
                    &["agentName", "name", "agentLabel", "label"],
                )
                .unwrap_or_default(),
                parent_desc: extract_string(&entity.payload, &["agentDesc", "description", "desc"])
                    .unwrap_or_default(),
                attachchilds: children,
            })
        })
        .collect();

    AttachAgentsDto { attachagents }
}

pub fn map_loaded_instances(patterns: &[RuntimePatternCommand]) -> AgentsLoadedInstancesDto {
    let agents_id = patterns
        .iter()
        .flat_map(|pattern| {
            pattern
                .pattern_agents
                .iter()
                .map(|agent| agent.agent_id.clone())
        })
        .collect::<Vec<_>>();
    let pattern_agents = patterns
        .iter()
        .flat_map(|pattern| {
            pattern
                .pattern_agents
                .iter()
                .map(map_runtime_pattern_agent_value)
        })
        .collect();

    AgentsLoadedInstancesDto {
        agents_id,
        pattern_agents,
    }
}

pub fn map_loaded_experiment_configs(
    experiment_config: Option<Value>,
) -> LoadedExperimentConfigsDto {
    LoadedExperimentConfigsDto {
        experiment_configs: experiment_config.into_iter().collect(),
    }
}

pub fn map_pattern_loaded_instances(
    patterns: &[RuntimePatternCommand],
) -> PatternAgentsLoadedInstancesDto {
    PatternAgentsLoadedInstancesDto {
        pattern_agents: patterns
            .iter()
            .map(|pattern| PatternAgentsLoadedInstancesItemDto {
                pattern_sig: pattern.pattern_sig.clone(),
                agentitems: pattern
                    .pattern_agents
                    .iter()
                    .map(|agent| PatternAgentsItemDto {
                        agent_id: agent.agent_id.clone(),
                        agent_key: agent.agent_key.clone().unwrap_or_default(),
                    })
                    .collect(),
            })
            .collect(),
    }
}

pub fn map_agent_loaded_infos(
    experiment: Option<ExperimentCommand>,
    experiment_config: Option<Value>,
    patterns: &[RuntimePatternCommand],
    design_entities: &[EntityRecord],
) -> AgentsLoadedInfosDto {
    let agents_id = patterns
        .iter()
        .flat_map(|pattern| {
            pattern
                .pattern_agents
                .iter()
                .map(|agent| agent.agent_id.clone())
        })
        .collect::<Vec<_>>();
    let loadedagents = patterns
        .iter()
        .flat_map(|pattern| pattern.pattern_agents.iter())
        .map(|agent| {
            let agent_data = find_agent_design_entity(design_entities, agent)
                .map(|entity| entity.payload.clone())
                .unwrap_or_else(|| json!({}));

            AgentsLoadedInfoDto {
                agent_id: agent.agent_id.clone(),
                pattern_data: map_runtime_pattern_agent_value(agent),
                agent_data,
            }
        })
        .collect();

    AgentsLoadedInfosDto {
        doe_config_sig: experiment
            .as_ref()
            .map(|item| item.doe_config_sig.clone())
            .unwrap_or_default(),
        doe_inst_signature: experiment
            .as_ref()
            .map(|item| item.doe_inst_signature.clone())
            .unwrap_or_default(),
        agents_id,
        loadedagents,
        experiment_config: experiment_config.unwrap_or_else(|| json!({})),
    }
}

pub fn map_script_version(version_code: i32) -> ScriptVersionDto {
    ScriptVersionDto {
        version_code: version_code.max(1),
    }
}

pub fn map_agent_sensingmedia_info(
    snapshot: AgentSensingMediaInfoSnapshot,
) -> AgentSensingmediaReturnDto {
    AgentSensingmediaReturnDto {
        agent_id: snapshot.agent_id,
        sensingmedia_id: snapshot.sensingmedia_id,
        request_code: snapshot.request_code,
        request_res: snapshot.request_res,
        sensor_center_lng: snapshot.sensor_center_lng,
        sensor_center_lat: snapshot.sensor_center_lat,
        sensor_center_hgt: snapshot.sensor_center_hgt,
        sensor_center_ref: snapshot.sensor_center_ref,
        sensor_pitch: snapshot.sensor_pitch,
        sensor_azimuth: snapshot.sensor_azimuth,
        res: snapshot.res,
        coordinate_freqs: snapshot
            .coordinate_freqs
            .into_iter()
            .map(|item| CoordinateFreqDto {
                lng: item.lng,
                lat: item.lat,
                hgt: item.hgt,
                ref_id: item.ref_id,
                loss: item.loss,
                gain: item.gain,
                powergained: item.powergained,
            })
            .collect(),
    }
}

pub fn map_check_route_path(dto: GeoDataDto) -> GeoJsonReturnDto {
    let resolution = dto.resolution.unwrap_or(1);
    let routes = dto
        .features
        .into_iter()
        .enumerate()
        .map(|(route_index, feature)| {
            let route_id = feature
                .properties
                .as_ref()
                .and_then(|properties| properties.agentrouteid.as_ref())
                .and_then(|route| route.routeid)
                .unwrap_or(route_index as i32);
            let agent_id = feature
                .properties
                .as_ref()
                .and_then(|properties| properties.agentrouteid.as_ref())
                .map(|route| route.agentid.clone())
                .unwrap_or_default();
            let color = feature
                .properties
                .as_ref()
                .and_then(|properties| properties.color.clone())
                .unwrap_or_else(|| "#00b894".to_string());
            let heightlimitdown = feature
                .properties
                .as_ref()
                .and_then(|properties| properties.heightlimitdown)
                .unwrap_or_default();
            let heightlimitup = feature
                .properties
                .as_ref()
                .and_then(|properties| properties.heightlimitup)
                .unwrap_or_default();

            GeoJsonLineFeatureDto {
                r#type: if feature.r#type.is_empty() {
                    "Feature".to_string()
                } else {
                    feature.r#type
                },
                properties: GeoJsonLinePropertiesDto {
                    agentrouteid: GeoJsonAgentRouteIdDto {
                        agentid: agent_id,
                        routeid: route_id,
                    },
                    color,
                    heightlimitdown,
                    heightlimitup,
                },
                geometry: GeoJsonLineGeometryDto {
                    r#type: if feature.geometry.r#type.is_empty() {
                        "LineString".to_string()
                    } else {
                        feature.geometry.r#type
                    },
                    coordinates: feature.geometry.coordinates,
                },
            }
        })
        .collect::<Vec<_>>();

    let points = routes
        .iter()
        .flat_map(|route| {
            route
                .geometry
                .coordinates
                .iter()
                .enumerate()
                .filter_map(|(point_index, coordinate)| {
                    if coordinate.len() < 2 {
                        return None;
                    }

                    Some(GeoJsonPointFeatureDto {
                        r#type: "Feature".to_string(),
                        properties: GeoJsonPointPropertiesDto {
                            pointid: point_index as i32,
                            height: route.properties.heightlimitdown,
                            color: route.properties.color.clone(),
                            agentrouteids: vec![route.properties.agentrouteid.clone()],
                        },
                        geometry: GeoJsonPointGeometryDto {
                            r#type: "Point".to_string(),
                            coordinates: vec![coordinate[0], coordinate[1]],
                        },
                    })
                })
                .collect::<Vec<_>>()
        })
        .collect::<Vec<_>>();

    GeoJsonReturnDto {
        routes: GeoJsonRoutesDto {
            r#type: if dto.r#type.is_empty() {
                "FeatureCollection".to_string()
            } else {
                dto.r#type
            },
            resolution,
            features: routes,
        },
        points: GeoJsonPointsDto {
            r#type: "FeatureCollection".to_string(),
            resolution,
            features: points,
        },
    }
}

pub fn map_action_script_check(dto: ActionScriptDto) -> ActionScriptReturnDto {
    let errors = validate_script_lines(&dto.axn_script, "axnScript");
    ActionScriptReturnDto {
        script: ActionScriptEchoDto {
            axn_script: dto.axn_script,
        },
        checkstatus: errors.is_empty(),
        errors: if errors.is_empty() {
            vec!["no errors".to_string()]
        } else {
            errors
        },
    }
}

pub fn map_ooda_script_check(dto: OodaScriptDto) -> OodaScriptReturnDto {
    let mut errors = validate_script_lines(&dto.ooda_script, "oodaScript");
    if dto.script_id.trim().is_empty() {
        errors.push("scriptId is empty".to_string());
    }

    OodaScriptReturnDto {
        script: OodaScriptEchoDto {
            script_id: dto.script_id,
            script_lang: dto.script_lang,
            ooda_version: dto.ooda_version,
            ooda_activated: dto.ooda_activated,
            ooda_usage_filter: dto.ooda_usage_filter,
            ooda_script: dto.ooda_script,
        },
        checkstatus: errors.is_empty(),
        errors: if errors.is_empty() {
            vec!["no errors".to_string()]
        } else {
            errors
        },
    }
}

fn map_agent_runtime_state(state: AgentRuntimeState) -> AgentRuntimeDto {
    AgentRuntimeDto {
        agent_runtime_id: state.agent_runtime_id,
        agents_id: state.agents_id,
        operate_status: state.operate_status,
        operate_error: state.operate_error,
    }
}

fn map_scene_snapshot(snapshot: SceneSnapshot) -> SceneDefinitionDto {
    SceneDefinitionDto {
        scene_id: snapshot.scene_id,
        description: snapshot.description,
        coordinate_reference: snapshot.coordinate_reference,
    }
}

fn map_unit_policy_snapshot(snapshot: UnitPolicySnapshot) -> UnitPolicyDto {
    UnitPolicyDto {
        distance_unit: snapshot.distance_unit,
        angle_unit: snapshot.angle_unit,
        velocity_unit: snapshot.velocity_unit,
    }
}

fn map_simulation_event(event: SimulationEventRecord) -> SimulationEventDto {
    SimulationEventDto {
        event_id: event.event_id,
        event_type: event.event_type,
        simid: event.simid,
        payload: event.payload,
        timestamp_ms: event.timestamp_ms,
    }
}

fn map_replay_frame(frame: ReplayFrameRecord) -> ReplayFrameDto {
    ReplayFrameDto {
        frame_index: frame.frame_index,
        channel: frame.channel,
        simid: frame.simid,
        payload: frame.payload,
    }
}

fn map_runtime_pattern_agent_value(agent: &gaeactor_core::RuntimePatternAgentCommand) -> Value {
    let mut object = agent.payload.as_object().cloned().unwrap_or_else(Map::new);

    object.insert("agentId".to_string(), Value::String(agent.agent_id.clone()));
    if let Some(value) = &agent.agent_inst_id {
        object.insert("agentInstId".to_string(), Value::String(value.clone()));
    }
    if let Some(value) = &agent.agent_entity_id {
        object.insert("agentEntityId".to_string(), Value::String(value.clone()));
    }
    if let Some(value) = &agent.agent_key {
        object.insert("agentKey".to_string(), Value::String(value.clone()));
    }
    if let Some(value) = &agent.instance_name {
        object.insert("instanceName".to_string(), Value::String(value.clone()));
    }
    if let Some(value) = &agent.agent_label {
        object.insert("agentLabel".to_string(), Value::String(value.clone()));
    }
    if let Some(value) = &agent.asm_parent_path {
        object.insert("asmParentPath".to_string(), Value::String(value.clone()));
    }
    if let Some(value) = agent.azimuth {
        object.insert("azimuth".to_string(), json!(value));
    }
    if let Some(value) = agent.speed0 {
        object.insert("speed0".to_string(), json!(value));
    }
    if let Some(value) = &agent.iffcode {
        object.insert("iffcode".to_string(), Value::String(value.clone()));
    }
    if !agent.cluster_codes.is_empty() {
        object.insert("clusterCodes".to_string(), json!(agent.cluster_codes));
    }
    if let Some(value) = agent.waypoints_index_active {
        object.insert("waypointsIndexActive".to_string(), json!(value));
    }
    if let Some(value) = agent.ncycles {
        object.insert("ncycles".to_string(), json!(value));
    }
    object.insert("waypointsCount".to_string(), json!(agent.waypoints_count));

    Value::Object(object)
}

fn find_entity<'a>(entities: &'a [EntityRecord], entity_id: &str) -> Option<&'a EntityRecord> {
    entities.iter().find(|entity| entity.entity_id == entity_id)
}

fn find_agent_design_entity<'a>(
    entities: &'a [EntityRecord],
    agent: &gaeactor_core::RuntimePatternAgentCommand,
) -> Option<&'a EntityRecord> {
    agent
        .agent_entity_id
        .as_deref()
        .and_then(|entity_id| find_entity(entities, entity_id))
        .or_else(|| find_entity(entities, &agent.agent_id))
        .or_else(|| {
            agent.agent_key.as_deref().and_then(|entity_kind| {
                entities
                    .iter()
                    .find(|entity| entity.entity_kind == entity_kind)
            })
        })
}

fn find_formation<'a>(
    formations: &'a [FormationSnapshot],
    query: &FormationQueryItemDto,
) -> Option<&'a FormationSnapshot> {
    match query.formationquerytype.as_str() {
        "code" => formations
            .iter()
            .find(|formation| formation.formation_code == query.formationqueryinfo),
        _ => formations
            .iter()
            .find(|formation| formation.formation_sig == query.formationqueryinfo),
    }
}

fn find_formation_for_agent<'a>(
    formations: &'a [FormationSnapshot],
    agent_id: &str,
) -> Option<&'a FormationSnapshot> {
    formations.iter().find(|formation| {
        formation
            .formation_members
            .iter()
            .any(|member| member.agent_id == agent_id)
    })
}

fn map_formation(formation: &FormationSnapshot) -> FormationItemDto {
    FormationItemDto {
        formation_sig: formation.formation_sig.clone(),
        formation_code: formation.formation_code.clone(),
        formation_name: formation.formation_name.clone(),
        formation_name_i18n: formation.formation_name_i18n.clone(),
        formation_pattern: formation.formation_pattern,
        formation_pattern_params: formation.formation_pattern_params.clone(),
        formation_members: formation
            .formation_members
            .iter()
            .map(|member| FormationMemberDto {
                agent_id: member.agent_id.clone(),
                agent_offsetx: member.agent_offsetx,
                agent_offsety: member.agent_offsety,
                agent_offsetz: member.agent_offsetz,
                is_main_root: member.is_main_root,
                member_level_path: member.member_level_path.clone(),
                member_index: member.member_index,
            })
            .collect(),
    }
}

fn build_edge_graph(edge_infos: &EdgeInfosDto) -> BTreeMap<String, Vec<String>> {
    let mut graph = BTreeMap::new();
    for edge in &edge_infos.edges {
        graph
            .entry(edge.n1.clone())
            .or_insert_with(Vec::new)
            .push(edge.n2.clone());
    }

    for values in graph.values_mut() {
        values.sort();
        values.dedup();
    }

    graph
}

fn build_reverse_edge_graph(edge_infos: &EdgeInfosDto) -> BTreeMap<String, Vec<String>> {
    let mut graph = BTreeMap::new();
    for edge in &edge_infos.edges {
        graph
            .entry(edge.n2.clone())
            .or_insert_with(Vec::new)
            .push(edge.n1.clone());
    }

    for values in graph.values_mut() {
        values.sort();
        values.dedup();
    }

    graph
}

fn collect_reachable_nodes(graph: &BTreeMap<String, Vec<String>>, start: &str) -> Vec<String> {
    if start.is_empty() {
        return Vec::new();
    }

    let mut visited = BTreeSet::new();
    let mut queue = VecDeque::from([start.to_string()]);

    while let Some(current) = queue.pop_front() {
        if let Some(neighbors) = graph.get(&current) {
            for neighbor in neighbors {
                if visited.insert(neighbor.clone()) {
                    queue.push_back(neighbor.clone());
                }
            }
        }
    }

    visited.into_iter().collect()
}

fn bfs_path(graph: &BTreeMap<String, Vec<String>>, start: &str, end: &str) -> Option<Vec<String>> {
    if start.is_empty() || end.is_empty() {
        return None;
    }
    if start == end {
        return Some(vec![start.to_string()]);
    }

    let mut queue = VecDeque::from([start.to_string()]);
    let mut visited = BTreeSet::from([start.to_string()]);
    let mut parent = BTreeMap::new();

    while let Some(current) = queue.pop_front() {
        if let Some(neighbors) = graph.get(&current) {
            for neighbor in neighbors {
                if visited.insert(neighbor.clone()) {
                    parent.insert(neighbor.clone(), current.clone());
                    if neighbor == end {
                        let mut path = vec![end.to_string()];
                        let mut cursor = end.to_string();

                        while let Some(previous) = parent.get(&cursor) {
                            path.push(previous.clone());
                            if previous == start {
                                path.reverse();
                                return Some(path);
                            }
                            cursor = previous.clone();
                        }
                    }
                    queue.push_back(neighbor.clone());
                }
            }
        }
    }

    None
}

fn find_sensing_media_item<'a>(payload: &'a Value, sensing_media_id: &str) -> Option<&'a Value> {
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
                == Some(sensing_media_id)
        })
}

fn empty_edge_params() -> EdgeInfosEdgeParamDto {
    EdgeInfosEdgeParamDto {
        modsig: Vec::new(),
        snr: Vec::new(),
        sinr: Vec::new(),
        bandwidth: Vec::new(),
        vardefs: Vec::new(),
        varpools: Vec::new(),
    }
}

fn extract_entity_string(entity: Option<&EntityRecord>, keys: &[&str]) -> String {
    entity
        .and_then(|item| extract_string(&item.payload, keys))
        .unwrap_or_default()
}

fn extract_sensing_media_statuses(payload: &Value) -> Vec<AgentSensingMediaStatusDto> {
    payload
        .get("agentsSeningMediasStatus")
        .or_else(|| payload.get("agentsSensingMediasStatus"))
        .or_else(|| payload.get("sensingMedias"))
        .and_then(Value::as_array)
        .into_iter()
        .flatten()
        .map(|item| AgentSensingMediaStatusDto {
            sensing_media_id: extract_string(
                item,
                &["sensingMediaId", "seningMediaId", "id", "mediaId"],
            )
            .unwrap_or_default(),
            sensing_media_field_id: extract_string(
                item,
                &["sensingMediaFieldId", "fieldId", "seningMediaFieldId"],
            )
            .unwrap_or_default(),
            sensing_media_field_key: extract_string(
                item,
                &["sensingMediaFieldKey", "fieldKey", "seningMediaFieldKey"],
            )
            .unwrap_or_default(),
            sensing_media_modsig: extract_string(
                item,
                &["sensingMediaModsig", "modsig", "seningMediaModsig"],
            )
            .unwrap_or_default(),
        })
        .collect()
}

fn collect_sensing_events(
    events: &[SimulationEventRecord],
    agent_id: &str,
) -> BTreeMap<String, Vec<Value>> {
    let mut grouped = BTreeMap::new();

    for event in events {
        let source_agent_id = extract_string(
            &event.payload,
            &["sourceAgentId", "agentId", "agnt_bid", "bid"],
        );
        if source_agent_id.as_deref() != Some(agent_id) {
            continue;
        }

        let Some(target_id) = extract_string(
            &event.payload,
            &["targetId", "agnt_aid", "aid", "target_id"],
        ) else {
            continue;
        };

        let modsig = extract_string(&event.payload, &["modsig", "sensingMediaModsig"])
            .unwrap_or_else(|| "default".to_string());

        grouped.entry(modsig).or_insert_with(Vec::new).push(json!({
            "agnt_aid": target_id,
            "agnt_bid": agent_id,
            "aidname": extract_string(&event.payload, &["aidname", "targetName"]),
            "aidtype": extract_string(&event.payload, &["aidtype", "targetType"]),
            "handleagentsId": extract_string_vec(&event.payload, &["handleagentsId", "handleAgentIds"]),
            "alon": extract_number(&event.payload, &["alon", "lon"]),
            "alat": extract_number(&event.payload, &["alat", "lat"]),
            "ahgt": extract_number(&event.payload, &["ahgt", "height"]),
            "blon": extract_number(&event.payload, &["blon", "ownLon"]),
            "blat": extract_number(&event.payload, &["blat", "ownLat"]),
            "bhgt": extract_number(&event.payload, &["bhgt", "ownHeight"]),
            "distab": extract_number(&event.payload, &["distab", "distance"]),
            "timestamp": event.timestamp_ms.to_string(),
        }));
    }

    grouped
}

fn collect_sensing_payloads(payload: &Value, agent_id: &str) -> BTreeMap<String, Vec<Value>> {
    let mut grouped = BTreeMap::new();

    if let Some(items) = payload
        .get("detectedTargets")
        .or_else(|| payload.get("targets"))
        .and_then(Value::as_array)
    {
        for item in items {
            if let Some(target_id) = extract_string(item, &["targetId", "agnt_aid", "aid", "id"]) {
                let modsig = extract_string(item, &["modsig", "sensingMediaModsig"])
                    .unwrap_or_else(|| "default".to_string());
                grouped.entry(modsig).or_insert_with(Vec::new).push(json!({
                    "agnt_aid": target_id,
                    "agnt_bid": agent_id,
                    "aidname": extract_string(item, &["aidname", "targetName", "name"]),
                    "aidtype": extract_string(item, &["aidtype", "targetType", "type"]),
                    "handleagentsId": extract_string_vec(item, &["handleagentsId", "handleAgentIds"]),
                    "alon": extract_number(item, &["alon", "lon"]),
                    "alat": extract_number(item, &["alat", "lat"]),
                    "ahgt": extract_number(item, &["ahgt", "height"]),
                    "distab": extract_number(item, &["distab", "distance"]),
                }));
            }
        }
    }

    grouped
}

fn extract_attach_relations(payload: &Value) -> Vec<(String, String)> {
    let mut relations = Vec::new();

    if let Some(items) = payload.get("subagents").and_then(Value::as_array) {
        for item in items {
            if let Some(agent_id) = extract_string(
                item,
                &[
                    "agentId",
                    "agentInstId",
                    "entitySignature",
                    "id",
                    "targetId",
                ],
            ) {
                let relation = extract_string(
                    item,
                    &["relationtype", "relationType", "agentlabel", "label"],
                )
                .unwrap_or_else(|| "child_attach".to_string());
                relations.push((relation, agent_id));
            }
        }
    }

    if relations.is_empty() {
        for attach_id in extract_string_vec(payload, &["attachagentids", "attachAgentIds"]) {
            relations.push(("child_attach".to_string(), attach_id));
        }
    }

    relations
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

fn extract_string_vec(value: &Value, keys: &[&str]) -> Vec<String> {
    keys.iter()
        .find_map(|key| {
            value.get(*key).and_then(Value::as_array).map(|items| {
                items
                    .iter()
                    .filter_map(|item| match item {
                        Value::String(text) => Some(text.clone()),
                        Value::Number(number) => Some(number.to_string()),
                        _ => None,
                    })
                    .collect::<Vec<_>>()
            })
        })
        .unwrap_or_default()
}

fn extract_number(value: &Value, keys: &[&str]) -> Option<f64> {
    keys.iter().find_map(|key| {
        value.get(*key).and_then(|item| match item {
            Value::Number(number) => number.as_f64(),
            Value::String(text) => text.parse::<f64>().ok(),
            _ => None,
        })
    })
}

fn extract_bool(value: &Value, keys: &[&str]) -> Option<bool> {
    keys.iter().find_map(|key| {
        value.get(*key).and_then(|item| match item {
            Value::Bool(flag) => Some(*flag),
            Value::String(text) => match text.as_str() {
                "true" | "1" => Some(true),
                "false" | "0" => Some(false),
                _ => None,
            },
            Value::Number(number) => number.as_i64().map(|raw| raw != 0),
            _ => None,
        })
    })
}

fn validate_script_lines(lines: &[String], field_name: &str) -> Vec<String> {
    let mut errors = Vec::new();
    if lines.is_empty() {
        errors.push(format!("{field_name} is empty"));
        return errors;
    }

    for (index, line) in lines.iter().enumerate() {
        if line.trim().is_empty() {
            errors.push(format!("{field_name}[{index}] is empty"));
            continue;
        }

        let left = line.chars().filter(|ch| *ch == '(').count();
        let right = line.chars().filter(|ch| *ch == ')').count();
        if left != right {
            errors.push(format!("{field_name}[{index}] parentheses mismatch"));
        }
    }

    errors
}
