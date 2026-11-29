package com.gaea.debugger.pojo;

import com.fasterxml.jackson.annotation.JsonProperty;
import com.fasterxml.jackson.databind.annotation.JsonSerialize;
import com.gaea.cmo.util.NumberToStringSerializer;
import lombok.Data;

import javax.persistence.Column;

/**
 * ActionDebug
 * <p>
 *
 * @author LRR
 * @since 2025/3/7
 */
@Data
public class ActionDebug {

    @Column(name = "id")
    @JsonProperty("id")
    private int id;

    @Column(name = "infoindex")
    @JsonProperty("infoindex")
    private int infoIndex;

    @Column(name = "agentid")
    @JsonProperty("agentid")
    @JsonSerialize(using = NumberToStringSerializer.class)
    private Number agentId;

    @Column(name = "timestamp")
    @JsonProperty("timestamp")
    private Number timestamp;

    @Column(name = "sim_time")
    @JsonProperty("sim_time")
    private Double simTime;

    @Column(name = "actionkeyword")
    @JsonProperty("actionkeyword")
    private String actionKeyword;

    @Column(name = "actioncalltype")
    @JsonProperty("actioncalltype")
    private String actionCallType;

    @Column(name = "actioncontent")
    @JsonProperty("actioncontent")
    private String actionContent;

    @Column(name = "actived")
    @JsonProperty("actived")
    private int actived;

    @Column(name = "axnRunningPlan")
    @JsonProperty("axnRunningPlan")
    private int axnRunningPlan;

    @Column(name = "childagentid")
    @JsonProperty("childagentid")
    @JsonSerialize(using = NumberToStringSerializer.class)
    private Number childAgentId;

    @Column(name = "parentagentid")
    @JsonProperty("parentagentid")
    @JsonSerialize(using = NumberToStringSerializer.class)
    private Number parentAgentId;

    @Column(name = "attachstatus")
    @JsonProperty("attachstatus")
    private int attachStatus;


}
