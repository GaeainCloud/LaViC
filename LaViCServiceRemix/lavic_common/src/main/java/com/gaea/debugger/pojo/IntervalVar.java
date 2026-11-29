package com.gaea.debugger.pojo;

import com.fasterxml.jackson.annotation.JsonProperty;
import com.fasterxml.jackson.databind.annotation.JsonSerialize;

import com.gaea.cmo.util.NumberToStringSerializer;
import lombok.Data;

import javax.persistence.Column;

/**
 * IntervalVar
 * <p>
 *
 * @author LRR
 * @since 2025/3/11
 */
@Data
public class IntervalVar {
    @Column(name = "id")
    @JsonProperty("id")
    private Integer id;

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
    private Double simTime;

    @Column(name = "fbb_alon")
    @JsonProperty("fbb_alon")
    private Double fbbAlon;

    @Column(name = "fbb_alat")
    @JsonProperty("fbb_alat")
    private Double fbbAlat;

    @Column(name = "fbb_ahgt")
    @JsonProperty("fbb_ahgt")
    private Double fbbAhgt;

    @Column(name = "fbb_abdist")
    @JsonProperty("fbb_abdist")
    private Double fbbAbdist;

    @Column(name = "fbb_aref")
    @JsonProperty("fbb_aref")
    private Number fbbAref;

    @Column(name = "fbb_asimtime")
    @JsonProperty("fbb_asimtime")
    private Double fbbAsimtime;

    @Column(name = "fbb_aid")
    @JsonProperty("fbb_aid")
    private Number fbbAid;

    @Column(name = "fbb_usage")
    @JsonProperty("fbb_usage")
    private Number fbbUsage;

    @Column(name = "fbb_modsig")
    @JsonProperty("fbb_modsig")
    @JsonSerialize(using = NumberToStringSerializer.class)
    private Number fbbModsig;

    @Column(name = "fbb_field")
    @JsonProperty("fbb_field")
    private Number fbbField;

    @Column(name = "fbb_poi_key")
    @JsonProperty("fbb_poi_key")
    private Number fbbPoiKey;

    @Column(name = "fbb_bid")
    @JsonProperty("fbb_bid")
    private Number fbbBid;

    @Column(name = "fbb_blon")
    @JsonProperty("fbb_blon")
    private Double fbbBlon;

    @Column(name = "fbb_blat")
    @JsonProperty("fbb_blat")
    private Double fbbBlat;

    @Column(name = "fbb_bhgt")
    @JsonProperty("fbb_bhgt")
    private Double fbbBhgt;

    @Column(name = "fbb_bref")
    @JsonProperty("fbb_bref")
    private Number fbbBref;

    @Column(name = "fbb_bsimtime")
    @JsonProperty("fbb_bsimtime")
    private Double fbbBsimtime;

    @Column(name = "fbb_event_type")
    @JsonProperty("fbb_event_type")
    private Double fbbEventType;

    @Column(name = "fbb_event_timestamp")
    @JsonProperty("fbb_event_timestamp")
    private Double fbbEventTimestamp;

    @Column(name = "fbb_a_sensingid")
    @JsonProperty("fbb_a_sensingid")
    private Number fbbASensingid;

    @Column(name = "fbb_self_id")
    @JsonProperty("fbb_self_id")
    private Number fbbSelfId;

    @Column(name = "fbb_self_iffcode")
    @JsonProperty("fbb_self_iffcode")
    private String fbbSelfIffcode;

    @Column(name = "fbb_a_iffcode")
    @JsonProperty("fbb_a_iffcode")
    private String fbbAIffcode;

    @Column(name = "fbb_b_iffcode")
    @JsonProperty("fbb_b_iffcode")
    private String fbbBIffcode;

    @Column(name = "fbb_sensorulidType")
    @JsonProperty("fbb_sensorulidType")
    private Double fbbSensorulidType;

    @Column(name = "fbb_entityulidType")
    @JsonProperty("fbb_entityulidType")
    private Double fbbEntityulidType;
}
