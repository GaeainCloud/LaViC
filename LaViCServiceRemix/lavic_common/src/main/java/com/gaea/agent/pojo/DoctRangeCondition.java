package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * DoctRangeCondition
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("仿真模型的条令距离条件")
@JsonIgnoreProperties(ignoreUnknown = true)
public class DoctRangeCondition {

    /**
     * 条令距离条件下限
     */
    @ApiModelProperty("条令距离条件下限")
    private Double rangeLowerLimit;

    /**
     *  条令距离条件上限
     */
    @ApiModelProperty("条令距离条件上限")
    private Double rangeHigherLimit;

    /**
     * 条令距离条件判断表达式(可选)
     */
    @ApiModelProperty("条令距离条件判断表达式(可选)")
    private String rangeExpression;
}
