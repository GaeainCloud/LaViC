package com.gaea.doe.neo4j;

import com.fasterxml.jackson.annotation.JsonProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

/**
 * The type Neo node property.
 */
@Data
@NoArgsConstructor
@AllArgsConstructor
public class NeoNodeProperty {

    /**
     * * id 唯一值
     */
    @JsonProperty("oodaId")
    private String id;

    /**
     * 目标高度
     */
    @JsonProperty("hgt")
    private double hight;


    /**
     * 目标纬度
     */
    @JsonProperty("lat")
    private double latitude;;


    /**
     * 目标经度
     */
    @JsonProperty("lon")
    private double longitude;;


    /**
     * 标参考点
     */
    @JsonProperty("ref")
    private int reference;

    /**
     * 目标仿真时间
     */
    @JsonProperty("sim_time")
    private double simTime;

    /**
     * 生命值
     */
    @JsonProperty("hp")
    private Double heathPoints;


    private NodeStatus status;

    /**
     * *名称
     */
    private String name;

    /**
     * 军标路径
     */
    private String icon;

    /**
     * 批次号
     */
    private String copyNo;

    /**
     * 运行号
     */
    private String recordSig;

    /**
     * 参与方
     */
    @JsonProperty("iffcode")
    private String iffcode;
}
