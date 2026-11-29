use gaeactor_core::{
    AgentTransSnapshot, ControlStateSnapshot, EvaluationPlanCommand, HandleAgentAssignment,
    HandleAgentAssignmentResult, PoiCommand, PoiCommandParameter, PoiCommandResult,
    ProgressCommand, ReviewControlCommand, ReviewLoadCommand, ScriptUpdateCommand,
};
use gaeactor_runtime::{AgentDtSnapshot, FormationAgentsChangeSnapshot};

use crate::dto::{
    ActionDto, ActionReturnDto, AgentDtDto, AgentOperateDto, AgentOperateReturnDto, AgentTransDto,
    AgentTransReturnDto, AgentTransTargetReturnDto, AgentsDtDto, FormationsAgentsChangeDto,
    FormationsAgentsChangeItemDto, HandleAgentsDto, HandleAgentsItemDto, HandleAgentsItemReturnDto,
    HandleAgentsReturnDto, PoiCmdDto, PoiCmdParameterDto, PoiCmdRsaDto, ProgressCtrlDto, ReviewDto,
    RunningSpeedDto, ScriptContentDto, ScriptDebugModeDto, SimulationCtrlDto,
};

pub fn map_progress(dto: ProgressCtrlDto) -> ProgressCommand {
    ProgressCommand {
        ctrltype: dto.ctrltype,
        ctrlparam: dto.ctrlparam,
        simid: dto.simid,
    }
}

pub fn map_running_speed(dto: RunningSpeedDto) -> ProgressCommand {
    let ctrlparam = if dto.ctrlparam.trim().is_empty() {
        dto.speed.to_string()
    } else {
        dto.ctrlparam
    };

    ProgressCommand {
        ctrltype: dto.ctrltype,
        ctrlparam,
        simid: None,
    }
}

pub fn map_running_speed_response(
    request: &RunningSpeedDto,
    response: ControlStateSnapshot,
) -> RunningSpeedDto {
    RunningSpeedDto {
        speed: response.ctrlparam.parse::<f64>().unwrap_or(request.speed),
        stepinterval: response
            .ctrlparam_status
            .unwrap_or_else(|| "successed".to_string()),
        ctrlparam: response.ctrlparam,
        ctrltype: response.ctrltype,
    }
}

pub fn map_poi_command(dto: PoiCmdDto) -> PoiCommand {
    PoiCommand {
        record_sig: dto.record_sig,
        poiname: dto.poiname,
        poicmd: dto.poicmd,
        pattern_id: dto.pattern_id,
        agent_id: dto.agent_id,
        parameters: dto.parameters.into_iter().map(map_poi_parameter).collect(),
    }
}

pub fn map_action(dto: ActionDto) -> (ActionDto, PoiCommand) {
    let request = dto.clone();
    let command = PoiCommand {
        record_sig: None,
        poiname: None,
        poicmd: None,
        pattern_id: None,
        agent_id: Some(dto.agent_id),
        parameters: vec![PoiCommandParameter {
            axn_keyword: dto.axn_keyword,
            axn_vars: Vec::new(),
        }],
    };
    (request, command)
}

pub fn map_review(dto: ReviewDto) -> ReviewLoadCommand {
    ReviewLoadCommand {
        reviewdata: dto.reviewdata,
        operate: dto.operate,
    }
}

pub fn map_review_control(dto: SimulationCtrlDto) -> ReviewControlCommand {
    ReviewControlCommand {
        ctrltype: dto.ctrltype,
        ctrlparam: dto.ctrlparam,
        simid: dto.simid,
        record_sig: dto.record_sig,
    }
}

pub fn map_evaluation_plan(payload: serde_json::Value) -> EvaluationPlanCommand {
    EvaluationPlanCommand { payload }
}

pub fn map_script_content(dto: ScriptContentDto) -> ScriptUpdateCommand {
    let content = if dto.content.trim().is_empty() {
        dto.script_content.join("\n")
    } else {
        dto.content
    };

    ScriptUpdateCommand {
        agent_id: dto.agent_id,
        script_type: dto.script_type,
        content,
    }
}

pub fn map_script_debug_mode(dto: ScriptDebugModeDto) -> (bool, Option<String>) {
    let enabled = dto
        .enabled
        .unwrap_or_else(|| dto.script_debug_print_mode.unwrap_or_default() > 0);
    let agent_id = dto.agent_id.and_then(|value| {
        let trimmed = value.trim();
        if trimmed.is_empty() {
            None
        } else {
            Some(trimmed.to_string())
        }
    });

    (enabled, agent_id)
}

pub fn map_script_debug_mode_response(
    enabled: bool,
    agent_id: Option<String>,
) -> ScriptDebugModeDto {
    ScriptDebugModeDto {
        enabled: Some(enabled),
        agent_id,
        script_debug_print_mode: Some(if enabled { 1 } else { 0 }),
    }
}

pub fn map_poi_command_rsa(dto: PoiCmdRsaDto) -> Result<PoiCommand, String> {
    let command_dto = map_poi_command_rsa_payload(&dto)?;
    Ok(map_poi_command(command_dto))
}

pub fn map_poi_command_rsa_payload(dto: &PoiCmdRsaDto) -> Result<PoiCmdDto, String> {
    decode_poi_cmd_rsa(dto)
}

pub fn map_handle_agents(dto: HandleAgentsDto) -> Vec<HandleAgentAssignment> {
    dto.handleagentids
        .into_iter()
        .map(map_handle_agents_item)
        .collect()
}

pub fn map_handle_agents_result(
    results: Vec<HandleAgentAssignmentResult>,
) -> HandleAgentsReturnDto {
    HandleAgentsReturnDto {
        handleagentids: results
            .into_iter()
            .map(|item| HandleAgentsItemReturnDto {
                handle_id: item.handle_id,
                target_id: item.target_id,
                status: item.status,
            })
            .collect(),
    }
}

pub fn map_agent_trans(dto: AgentTransDto) -> AgentTransDto {
    dto
}

pub fn map_agent_trans_response(snapshot: AgentTransSnapshot) -> AgentTransReturnDto {
    AgentTransReturnDto {
        agent_id: snapshot.agent_id,
        sensingmediamodsig: snapshot.sensingmediamodsig,
        transswitch: snapshot.transswitch,
        bset: snapshot.bset,
        detected_target_ids: snapshot.detected_target_ids,
        curselect_target_id: snapshot
            .curselect_target_id
            .unwrap_or_else(|| "-1".to_string()),
        statuserror: snapshot.statuserror,
    }
}

pub fn map_agent_trans_target_response(
    request: &AgentTransDto,
    snapshot: AgentTransSnapshot,
) -> AgentTransTargetReturnDto {
    AgentTransTargetReturnDto {
        agent_id: snapshot.agent_id,
        sensingmediamodsig: snapshot.sensingmediamodsig,
        selecttargetid: request.selecttargetid.clone(),
        curselect_target_id: snapshot
            .curselect_target_id
            .unwrap_or_else(|| "-1".to_string()),
        statuserror: snapshot.statuserror,
    }
}

pub fn map_poi_command_response(mut dto: PoiCmdDto, result: &PoiCommandResult) -> PoiCmdDto {
    if result.processed {
        if dto
            .poiname
            .as_deref()
            .is_some_and(|value| !value.is_empty())
            && dto.poicmd.as_deref().is_some_and(|value| !value.is_empty())
        {
            if let Some(poiname) = &mut dto.poiname {
                poiname.push_str("-success");
            }
        } else if dto
            .agent_id
            .as_deref()
            .is_some_and(|value| !value.is_empty())
            && result.actions_applied > 0
        {
            if let Some(agent_id) = &mut dto.agent_id {
                agent_id.push_str("-success");
            }
        }
    }

    dto
}

pub fn map_action_response(request: ActionDto, result: &PoiCommandResult) -> ActionReturnDto {
    ActionReturnDto {
        agent_action: request,
        axn_status: if result.processed {
            "successed".to_string()
        } else {
            "failed".to_string()
        },
        axn_error: if result.diagnostics.is_empty() {
            String::new()
        } else {
            result.diagnostics.join("; ")
        },
    }
}

pub fn map_agent_operate_response(
    request: AgentOperateDto,
    applied: bool,
) -> AgentOperateReturnDto {
    AgentOperateReturnDto {
        agent_operate: request,
        operate_status: if applied {
            "successed".to_string()
        } else {
            "failed".to_string()
        },
        operate_error: if applied {
            String::new()
        } else {
            "agent_id_unknown".to_string()
        },
    }
}

pub fn map_formations_agents_change(
    dto: FormationsAgentsChangeDto,
) -> Vec<FormationAgentsChangeSnapshot> {
    dto.formationagents
        .into_iter()
        .map(|item| FormationAgentsChangeSnapshot {
            formationstr: item.formationstr,
            formationcode: item.formationcode,
            agentid: item.agentid,
            operate: item.operate,
            benableautocreatefromation: item.benableautocreatefromation,
            status: item.status,
        })
        .collect()
}

pub fn map_formations_agents_change_response(
    items: Vec<FormationAgentsChangeSnapshot>,
) -> FormationsAgentsChangeDto {
    FormationsAgentsChangeDto {
        formationagents: items
            .into_iter()
            .map(|item| FormationsAgentsChangeItemDto {
                formationstr: item.formationstr,
                formationcode: item.formationcode,
                agentid: item.agentid,
                operate: item.operate,
                benableautocreatefromation: item.benableautocreatefromation,
                status: item.status,
            })
            .collect(),
    }
}

pub fn map_agents_dt(dto: AgentsDtDto) -> Vec<AgentDtSnapshot> {
    dto.agentsdt
        .into_iter()
        .map(|item| AgentDtSnapshot {
            agent_id: item.agent_id,
            type_name: item.type_name,
            dt: item.dt,
            ncycles: item.ncycles,
            status: item.status,
        })
        .collect()
}

pub fn map_agents_dt_response(items: Vec<AgentDtSnapshot>) -> AgentsDtDto {
    AgentsDtDto {
        agentsdt: items
            .into_iter()
            .map(|item| AgentDtDto {
                agent_id: item.agent_id,
                type_name: item.type_name,
                dt: item.dt,
                ncycles: item.ncycles,
                status: item.status,
            })
            .collect(),
    }
}

fn map_poi_parameter(dto: PoiCmdParameterDto) -> PoiCommandParameter {
    PoiCommandParameter {
        axn_keyword: dto.axn_keyword.unwrap_or_default(),
        axn_vars: dto.axn_vars,
    }
}

fn decode_poi_cmd_rsa(dto: &PoiCmdRsaDto) -> Result<PoiCmdDto, String> {
    if let Ok(command) = serde_json::from_str::<PoiCmdDto>(&dto.payload) {
        return Ok(command);
    }

    // TODO: add RSA private-key decryption when phase 1 requires the legacy encrypted payload.
    let decoded = decode_base64(dto.payload.trim())
        .map_err(|error| format!("payload_base64_invalid: {error}"))?;
    serde_json::from_slice::<PoiCmdDto>(&decoded)
        .map_err(|error| format!("payload_json_invalid: {error}"))
}

fn decode_base64(input: &str) -> Result<Vec<u8>, String> {
    let mut output = Vec::new();
    let mut buffer = [0u8; 4];
    let mut buffer_len = 0usize;

    for byte in input.bytes().filter(|byte| !byte.is_ascii_whitespace()) {
        let value = match byte {
            b'A'..=b'Z' => byte - b'A',
            b'a'..=b'z' => byte - b'a' + 26,
            b'0'..=b'9' => byte - b'0' + 52,
            b'+' => 62,
            b'/' => 63,
            b'=' => 64,
            _ => return Err(format!("unexpected character `{}`", byte as char)),
        };

        buffer[buffer_len] = value;
        buffer_len += 1;

        if buffer_len == 4 {
            output.push((buffer[0] << 2) | (buffer[1] >> 4));
            if buffer[2] != 64 {
                output.push((buffer[1] << 4) | (buffer[2] >> 2));
            }
            if buffer[3] != 64 {
                output.push((buffer[2] << 6) | buffer[3]);
            }
            buffer_len = 0;
        }
    }

    if buffer_len != 0 {
        return Err("incomplete base64 chunk".to_string());
    }

    Ok(output)
}

fn map_handle_agents_item(dto: HandleAgentsItemDto) -> HandleAgentAssignment {
    HandleAgentAssignment {
        handle_id: dto.handle_id,
        target_id: dto.target_id,
        handleagents_id: dto.handleagents_id,
    }
}
