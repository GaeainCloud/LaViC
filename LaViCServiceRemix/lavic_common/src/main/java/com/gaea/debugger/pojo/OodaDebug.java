package com.gaea.debugger.pojo;

import com.fasterxml.jackson.annotation.JsonProperty;
import com.fasterxml.jackson.databind.annotation.JsonSerialize;

import com.gaea.cmo.util.NumberToStringSerializer;
import lombok.Data;

import javax.persistence.Column;

/**
 * OodaDebugger
 * <p>
 *
 * @author LRR
 * @since 2025/3/7
 */
@Data
public class OodaDebug {

    @Column(name = "id")
    @JsonProperty("id")
    private int id;

    @Column(name = "infoindex")
    @JsonProperty("infoindex")
    private Number infoIndex;

    @Column(name = "src")
    private String src;

    @Column(name = "dst")
    private String dst;

    @Column(name = "src_agentid")
    @JsonProperty("src_agentid")
    @JsonSerialize(using = NumberToStringSerializer.class)
    private Number srcAgentId;

    @Column(name = "dst_agentid")
    @JsonProperty("dst_agentid")
    @JsonSerialize(using = NumberToStringSerializer.class)
    private Number dstAgentId;

    @Column(name = "ooda_type")
    @JsonProperty("ooda_type")
    private String oodaType;

    @Column(name = "ooda_sim_timestamp")
    @JsonProperty("ooda_sim_timestamp")
    private Number oodaSimTimestamp;

    @Column(name = "src_lon")
    @JsonProperty("src_lon")
    private double srcLon;

    @Column(name = "src_lat")
    @JsonProperty("src_lat")
    private double srcLat;

    @Column(name = "src_hgt")
    @JsonProperty("src_hgt")
    private double srcHgt;

    @Column(name = "src_ref")
    @JsonProperty("src_ref")
    private Number srcRef;

    @Column(name = "src_sim_timestamp")
    @JsonProperty("src_sim_timestamp")
    private Number srcSimTimestamp;

    @Column(name = "dst_lon")
    @JsonProperty("dst_lon")
    private double dstLon;

    @Column(name = "dst_lat")
    @JsonProperty("dst_lat")
    private double dstLat;

    @Column(name = "dst_hgt")
    @JsonProperty("dst_hgt")
    private double dstHgt;

    @Column(name = "dst_ref")
    @JsonProperty("dst_ref")
    private Number dstRef;

    @Column(name = "dst_sim_timestamp")
    @JsonProperty("dst_sim_timestamp")
    private Number dstSimTimestamp;

}
