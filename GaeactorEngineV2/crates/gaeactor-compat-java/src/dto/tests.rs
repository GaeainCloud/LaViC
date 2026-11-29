use serde_json::json;

use crate::dto::{
    AgentTransDto, AgentsDtDto, EdgeInfosPathQueryDto, EdgeInfosQueryDto, EventsPageDto,
    ExperimentDataDto, ExperimentDto, FormationsAgentsChangeDto, GeoDataDto, HistoryQueryDto,
    PoiCmdDto, PoiCmdRsaDto, RecordCtrlDto, RunningSpeedDto, RuntimeDataDto, ScriptContentDto,
    ScriptContentQueryDto, ScriptDebugModeDto, SensingMediaQueryStatusDto, SimulationCtrlDto,
};

#[test]
fn experiment_dto_defaults_operate_to_append_to_run() {
    let dto: ExperimentDto = serde_json::from_value(json!({
        "doeConfigSig": "cfg-1",
        "doeInstSignature": "inst-1"
    }))
    .expect("experiment dto should deserialize");

    assert_eq!(dto.operate, "appendToRun");
}

#[test]
fn runtime_data_dto_accepts_legacy_null_collections() {
    let dto: RuntimeDataDto = serde_json::from_value(json!({
        "patternSig": "pattern-1",
        "patternAgents": [{
            "agentId": "runtime-1",
            "clusterCodes": [1, "2"],
            "waypoints": null
        }],
        "timelines": null
    }))
    .expect("runtime data dto should deserialize null legacy collections");

    assert!(dto.timelines.is_empty());
    assert_eq!(dto.pattern_agents[0].cluster_codes, vec!["1", "2"]);
    assert!(dto.pattern_agents[0].waypoints.is_empty());
}

#[test]
fn simulation_ctrl_defaults_ctrltype_to_processctrl() {
    let dto: SimulationCtrlDto = serde_json::from_value(json!({
        "ctrlparam": "pause"
    }))
    .expect("simulation ctrl dto should deserialize");

    assert_eq!(dto.ctrltype, "processctrl");
}

#[test]
fn poi_cmd_defaults_empty_parameters() {
    let dto: PoiCmdDto = serde_json::from_value(json!({
        "agentId": "runtime-1"
    }))
    .expect("poi cmd dto should deserialize");

    assert_eq!(dto.agent_id.as_deref(), Some("runtime-1"));
    assert!(dto.parameters.is_empty());
}

#[test]
fn history_query_defaults_limit_to_safe_window() {
    let dto: HistoryQueryDto =
        serde_json::from_value(json!({})).expect("history query should deserialize");

    assert_eq!(dto.limit, 50);
}

#[test]
fn events_page_dto_supports_legacy_and_cli_page_size_fields() {
    let dto: EventsPageDto = serde_json::from_value(json!({
        "pageNum": 2,
        "agentsPerPage": 15
    }))
    .expect("events page dto should deserialize");

    assert_eq!(dto.page_num, 2);
    assert_eq!(dto.page_size(), 15);
}

#[test]
fn record_ctrl_dto_roundtrips_boolean_flag() {
    let dto: RecordCtrlDto =
        serde_json::from_value(json!({"ctrl": true})).expect("record ctrl should deserialize");

    assert!(dto.ctrl);
}

#[test]
fn agent_trans_dto_supports_legacy_fields() {
    let dto: AgentTransDto = serde_json::from_value(json!({
        "agentId": "agent-1",
        "sensingmediamodsig": "200",
        "transswitch": true,
        "bset": false,
        "selecttargetid": "target-1"
    }))
    .expect("agent trans dto should deserialize");

    assert_eq!(dto.agent_id, "agent-1");
    assert_eq!(dto.sensingmediamodsig, "200");
    assert_eq!(dto.selecttargetid, "target-1");
}

#[test]
fn geodata_dto_preserves_route_features() {
    let dto: GeoDataDto = serde_json::from_value(json!({
        "type": "FeatureCollection",
        "resolution": 2,
        "features": [{
            "type": "Feature",
            "geometry": {
                "type": "LineString",
                "coordinates": [[113.2, 23.1], [113.3, 23.2]]
            }
        }]
    }))
    .expect("geo data dto should deserialize");

    assert_eq!(dto.resolution, Some(2));
    assert_eq!(dto.features.len(), 1);
    assert_eq!(dto.features[0].geometry.coordinates.len(), 2);
}

#[test]
fn poi_cmd_rsa_dto_roundtrips_payload_shape() {
    let dto: PoiCmdRsaDto = serde_json::from_value(json!({
        "payload": "{\"agentId\":\"1\"}",
        "keyPath": "cfg/rsa_private.pem",
        "padding": "PKCS1"
    }))
    .expect("poi cmd rsa dto should deserialize");

    assert_eq!(dto.key_path, "cfg/rsa_private.pem");
    assert_eq!(dto.padding, "PKCS1");
}

#[test]
fn running_speed_dto_defaults_ctrltype_to_prgctrl() {
    let dto: RunningSpeedDto = serde_json::from_value(json!({
        "speed": 3.5,
        "ctrlparam": "3.5"
    }))
    .expect("running speed dto should deserialize");

    assert_eq!(dto.ctrltype, "prgctrl");
    assert_eq!(dto.speed, 3.5);
}

#[test]
fn agents_dt_dto_preserves_legacy_batch_shape() {
    let dto: AgentsDtDto = serde_json::from_value(json!({
        "agentsdt": [{
            "agentId": "agent-1",
            "type": "set_dt_ncycles",
            "dt": 0.25,
            "ncycles": 6,
            "status": "successed"
        }]
    }))
    .expect("agents dt dto should deserialize");

    assert_eq!(dto.agentsdt.len(), 1);
    assert_eq!(dto.agentsdt[0].agent_id, "agent-1");
    assert_eq!(dto.agentsdt[0].type_name, "set_dt_ncycles");
}

#[test]
fn formations_agents_change_dto_preserves_legacy_shape() {
    let dto: FormationsAgentsChangeDto = serde_json::from_value(json!({
        "formationagents": [{
            "formationstr": "formation-alpha",
            "formationcode": "ALPHA",
            "agentid": "agent-1",
            "operate": "moveto_sig",
            "benableautocreatefromation": true
        }]
    }))
    .expect("formations agents change dto should deserialize");

    assert_eq!(dto.formationagents.len(), 1);
    assert_eq!(dto.formationagents[0].operate, "moveto_sig");
    assert!(dto.formationagents[0].benableautocreatefromation);
}

#[test]
fn edge_and_sensing_query_dtos_preserve_legacy_fields() {
    let edge_query: EdgeInfosQueryDto = serde_json::from_value(json!({
        "agentstart": "agent-1",
        "querytype": "neighbors_src"
    }))
    .expect("edge infos query should deserialize");
    assert_eq!(edge_query.agentstart, "agent-1");

    let path_query: EdgeInfosPathQueryDto = serde_json::from_value(json!({
        "agentstart": "agent-1",
        "agentend": "agent-2"
    }))
    .expect("edge path query should deserialize");
    assert_eq!(path_query.agentend, "agent-2");

    let sensing_query: SensingMediaQueryStatusDto = serde_json::from_value(json!({
        "seningMediaIds": ["sm-1", "sm-2"]
    }))
    .expect("sensing media query should deserialize");
    assert_eq!(sensing_query.sening_media_ids.len(), 2);
}

#[test]
fn experiment_data_dto_preserves_nested_payload() {
    let dto: ExperimentDataDto = serde_json::from_value(json!({
        "data": {
            "key": "value",
            "nested": { "flag": true }
        }
    }))
    .expect("experiment data dto should deserialize");

    assert_eq!(dto.data["nested"]["flag"], true);
}

#[test]
fn script_content_dto_supports_roadmap_and_legacy_fields() {
    let dto: ScriptContentDto = serde_json::from_value(json!({
        "agentId": "uav-001",
        "scriptId": "axn",
        "scriptContent": ["line-1", "line-2"]
    }))
    .expect("script content dto should deserialize");

    assert_eq!(dto.agent_id, "uav-001");
    assert_eq!(dto.script_type, "axn");
    assert_eq!(dto.script_content.len(), 2);
}

#[test]
fn script_debug_mode_dto_supports_legacy_print_mode() {
    let dto: ScriptDebugModeDto = serde_json::from_value(json!({
        "scriptDebugPrintMode": 1,
        "agentId": "uav-001"
    }))
    .expect("script debug dto should deserialize");

    assert_eq!(dto.script_debug_print_mode, Some(1));
    assert_eq!(dto.agent_id.as_deref(), Some("uav-001"));
}

#[test]
fn script_content_query_dto_supports_legacy_script_id_alias() {
    let dto: ScriptContentQueryDto = serde_json::from_value(json!({
        "agentId": "uav-001",
        "scriptId": "axn"
    }))
    .expect("script content query dto should deserialize");

    assert_eq!(dto.agent_id, "uav-001");
    assert_eq!(dto.script_type.as_deref(), Some("axn"));
}
