package com.gaea.debugger.pojo;

import com.fasterxml.jackson.annotation.JsonProperty;

import com.fasterxml.jackson.databind.annotation.JsonSerialize;
import com.gaea.cmo.util.NumberToStringSerializer;
import lombok.Data;

import javax.persistence.Column;

/**
 * AgentInstPos
 * 实例位置
 *
 * @author LRR
 * @since 2025/3/11
 */
@Data
public class AgentInstPos {
    @Column(name = "id")
    @JsonProperty("id")
    private Integer id;

    @Column(name = "infoindex")
    @JsonProperty("infoindex")
    private Integer infoIndex;

    @Column(name = "agentid")
    @JsonProperty("agentid")
    @JsonSerialize(using = NumberToStringSerializer.class)
    private Number agentId;

    @Column(name = "timestamp")
    @JsonProperty("timestamp")
    private Number timestamp;

    @Column(name = "agentkeyword")
    @JsonProperty("agentkeyword")
    private String agentKeyword;

    @Column(name = "sim_time")
    @JsonProperty("sim_time")
    private Number simTime;

    @Column(name = "time_step")
    @JsonProperty("time_step")
    private Number timeStep;

    @Column(name = "path_length")
    @JsonProperty("path_length")
    private Double pathLength;

    @Column(name = "longitude")
    @JsonProperty("longitude")
    private Double longitude;

    @Column(name = "latitude")
    @JsonProperty("latitude")
    private Double latitude;

    @Column(name = "amsl")
    @JsonProperty("amsl")
    private Double amsl;

    @Column(name = "ref")
    @JsonProperty("ref")
    private Number ref;

    @Column(name = "roll")
    @JsonProperty("roll")
    private Double roll;

    @Column(name = "pitch")
    @JsonProperty("pitch")
    private Double pitch;

    @Column(name = "yaw")
    @JsonProperty("yaw")
    private Double yaw;

    @Column(name = "speed")
    @JsonProperty("speed")
    private Double speed;

    @Column(name = "missionable")
    @JsonProperty("missionable")
    private Number missionable;

    @Column(name = "isnavigating")
    @JsonProperty("isnavigating")
    private Number isNavigating;

    @Column(name = "working_AgentLifeSpanstatus")
    @JsonProperty("working_AgentLifeSpanstatus")
    private Number workingAgentLifeSpanStatus;

    @Column(name = "clear_AgentLifeSpanstatus")
    @JsonProperty("clear_AgentLifeSpanstatus")
    private Number clearAgentLifeSpanStatus;

    @Column(name = "parentagentid")
    @JsonProperty("parentagentid")
    @JsonSerialize(using = NumberToStringSerializer.class)
    private Number parentAgentId;
}
