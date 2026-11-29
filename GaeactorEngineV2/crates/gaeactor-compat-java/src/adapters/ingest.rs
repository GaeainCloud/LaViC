use gaeactor_core::{
    AgentBatch, AgentSeed, BuildingInput, ExperimentCommand, ExperimentDataCommand,
    RuntimePatternAgentCommand, RuntimePatternCommand, RuntimeTimelineCommand, WeatherInput,
};
use serde_json::Value;

use crate::dto::{
    AgentInputDto, AgentListDto, ExperimentDataDto, GaeactorBuildDto, GaeactorWeatherDto,
    RuntimeDataDto, RuntimePatternAgentDto, RuntimeTimelineDto,
};

pub fn map_experiment(
    doe_config_sig: String,
    doe_inst_signature: String,
    operate: String,
) -> ExperimentCommand {
    ExperimentCommand {
        doe_config_sig,
        doe_inst_signature,
        operate,
    }
}

pub fn map_agent_list(dto: AgentListDto) -> AgentBatch {
    AgentBatch {
        agents: dto
            .agents
            .into_iter()
            .enumerate()
            .map(|(index, agent)| map_agent_seed(agent, index))
            .collect(),
    }
}

pub fn map_runtime_data(dto: RuntimeDataDto) -> RuntimePatternCommand {
    RuntimePatternCommand {
        pattern_sig: dto.pattern_sig,
        pattern_name: dto.pattern_name,
        pattern_name_i18n: dto.pattern_name_i18n,
        pattern_note: dto.pattern_note,
        pattern_agents: dto
            .pattern_agents
            .into_iter()
            .map(map_runtime_pattern_agent)
            .collect(),
        timelines: dto
            .timelines
            .into_iter()
            .enumerate()
            .map(|(index, timeline)| map_runtime_timeline(timeline, index))
            .collect(),
        audit: dto.audit,
    }
}

pub fn map_weather(dto: GaeactorWeatherDto) -> WeatherInput {
    WeatherInput {
        area_id: dto.area_id,
        model_json: dto.model_json,
    }
}

pub fn map_building(dto: GaeactorBuildDto) -> BuildingInput {
    BuildingInput {
        area_id: dto.area_id,
        geo_json: dto.geo_json,
    }
}

pub fn map_experiment_config(payload: Value) -> Value {
    payload
}

pub fn map_experiment_data(dto: ExperimentDataDto) -> ExperimentDataCommand {
    ExperimentDataCommand { data: dto.data }
}

fn map_runtime_pattern_agent(dto: RuntimePatternAgentDto) -> RuntimePatternAgentCommand {
    let payload = build_pattern_agent_payload(&dto);

    RuntimePatternAgentCommand {
        agent_id: dto.agent_id,
        agent_inst_id: dto.agent_inst_id,
        agent_entity_id: dto.agent_entity_id,
        agent_key: dto.agent_key,
        instance_name: dto.instance_name,
        agent_label: dto.agent_label,
        asm_parent_path: dto.asm_parent_path,
        azimuth: dto.azimuth,
        speed0: dto.speed0,
        iffcode: dto.iffcode,
        cluster_codes: dto.cluster_codes,
        waypoints_index_active: dto.waypoints_index_active,
        ncycles: dto.ncycles,
        waypoints_count: dto.waypoints.len(),
        payload,
    }
}

fn map_runtime_timeline(dto: RuntimeTimelineDto, index: usize) -> RuntimeTimelineCommand {
    let payload = build_timeline_payload(&dto);
    let time_event_agent_id = dto
        .time_event_agent_id
        .clone()
        .unwrap_or_else(|| format!("timeline-agent-{index}"));

    RuntimeTimelineCommand {
        time_event_agent_id,
        time_event_agent_info: dto.time_event_agent_info,
        time_event_count: dto.time_events.len(),
        payload,
    }
}

fn map_agent_seed(agent: AgentInputDto, index: usize) -> AgentSeed {
    let payload = build_agent_payload(&agent);

    AgentSeed {
        entity_id: resolve_agent_entity_id(&agent, index),
        entity_kind: resolve_agent_entity_kind(&agent),
        payload,
    }
}

fn resolve_agent_entity_id(agent: &AgentInputDto, index: usize) -> String {
    agent
        .agent_id
        .clone()
        .or_else(|| agent.agent_inst_id.clone())
        .or_else(|| agent.entity_signature.clone())
        .or_else(|| agent.agent_key.clone())
        .unwrap_or_else(|| format!("agent-{index}"))
}

fn resolve_agent_entity_kind(agent: &AgentInputDto) -> String {
    agent
        .agent_key
        .clone()
        .or_else(|| agent.agent_type.clone())
        .unwrap_or_else(|| "generic-agent".to_string())
}

fn build_agent_payload(dto: &AgentInputDto) -> Value {
    serde_json::to_value(dto).expect("agent dto should serialize")
}

fn build_pattern_agent_payload(dto: &RuntimePatternAgentDto) -> Value {
    serde_json::to_value(dto).expect("runtime pattern agent dto should serialize")
}

fn build_timeline_payload(dto: &RuntimeTimelineDto) -> Value {
    serde_json::to_value(dto).expect("runtime timeline dto should serialize")
}
