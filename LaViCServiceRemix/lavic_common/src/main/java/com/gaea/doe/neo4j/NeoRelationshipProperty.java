package com.gaea.doe.neo4j;

import com.fasterxml.jackson.annotation.JsonProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

/**
 * The type Neo relationship property.
 */
@Data
@NoArgsConstructor
@AllArgsConstructor
public class NeoRelationshipProperty {
    /**
     * *关系
     */
    private String oodaType;

    /**
     * * updateTime
     */
    @JsonProperty("update_time")
    private Double updateTime;

    /**
     * 仿真时间
     */
    @JsonProperty("update_sim_time")
    private Double updateSimTime;

    /**
     * * 次数
     */
    private Integer count;

    /**
     * 是否活跃
     * true: 未断开
     * false: 已断开
     */
    private boolean activate = false;

}
