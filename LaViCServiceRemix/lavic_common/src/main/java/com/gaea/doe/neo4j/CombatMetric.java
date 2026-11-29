package com.gaea.doe.neo4j;

import lombok.Data;

import java.util.Map;


/**
 * OODA环战技指标
 */
@Data
public class CombatMetric {

    /**
     * 体系贡献率
     */
    private Map<Long, Double> ratioMap;

    /**
     * 战损比
     */
    private Map<String,Integer>  killRadio;

    /**
     * 命中率
     */
    private Double hitRate;
}
