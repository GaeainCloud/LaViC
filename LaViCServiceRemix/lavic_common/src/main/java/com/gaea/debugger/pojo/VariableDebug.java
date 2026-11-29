package com.gaea.debugger.pojo;

import com.fasterxml.jackson.annotation.JsonProperty;
import com.fasterxml.jackson.databind.annotation.JsonSerialize;
import com.gaea.cmo.util.NumberToStringSerializer;
import lombok.Data;

import javax.persistence.Column;

/**
 * VariableDebug
 * <p>
 *
 * @author LRR
 * @since 2025/3/7
 */
@Data
public class VariableDebug {

    @Column(name = "id")
    @JsonProperty("id")
    private int id;

    @Column(name = "infoindex")
    @JsonProperty("infoindex")
    private Number infoIndex;

    @Column(name = "agentid")
    @JsonProperty("agentid")
    @JsonSerialize(using = NumberToStringSerializer.class)
    private Number agentId;

    @Column(name = "timestamp")
    @JsonProperty("timestamp")
    private Number timestamp;

    @Column(name = "sim_time")
    @JsonProperty("sim_time")
    private Number simTime;

    @Column(name = "varname")
    @JsonProperty("varname")
    private String varName;

    @Column(name = "content_integer")
    @JsonProperty("content_integer")
    private Number contentInteger;

    @Column(name = "content_number")
    @JsonProperty("content_number")
    private double contentNumber;

    @Column(name = "content_string")
    @JsonProperty("content_string")
    private String contentString;

    @Column(name = "content_position_x")
    @JsonProperty("content_position_x")
    private double contentPositionX;

    @Column(name = "content_position_y")
    @JsonProperty("content_position_y")
    private double contentPositionY;

    @Column(name = "content_position_z")
    @JsonProperty("content_position_z")
    private double contentPositionZ;

    @Column(name = "content_location_lon")
    @JsonProperty("content_location_lon")
    private double contentLocationLon;

    @Column(name = "content_location_lat")
    @JsonProperty("content_location_lat")
    private double contentLocationLat;

    @Column(name = "content_location_hgt")
    @JsonProperty("content_location_hgt")
    private double contentLocationHgt;

    @Column(name = "content_location_ref")
    @JsonProperty("content_location_ref")
    private Number contentLocationRef;

    @Column(name = "content_sim_timestamp")
    @JsonProperty("content_sim_timestamp")
    private Number contentSimTimestamp;

    @Column(name = "data_type")
    @JsonProperty("data_type")
    private String dataType;

}
