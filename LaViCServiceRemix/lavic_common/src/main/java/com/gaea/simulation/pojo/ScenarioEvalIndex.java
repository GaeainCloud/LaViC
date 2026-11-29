package com.gaea.simulation.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.agent.pojo.Variable;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Scenario eval index.
 */
@Data
@ApiModel("体系推演评估体系")
@JsonIgnoreProperties(ignoreUnknown = true)
public class ScenarioEvalIndex {
    /**
     * 想定评估指标指纹
     */
    @ApiModelProperty("想定评估指标指纹")
    private String scenarioEvalIndexSig;

    /**
     * 想定评估指标名称
     */
    @ApiModelProperty("想定评估指标名称")
    private String scenarioEvalIndexName;

    /**
     * 想定评估指标名称中文
     */
    @ApiModelProperty("想定评估指标名称中文")
    private String scenarioEvalIndexNameI18n;

    /**
     * 想定评估指标参数列表
     */
    @ApiModelProperty("想定评估指标参数列表")
    private List<Variable> scenarioEvalIndexVars;

    /**
     * 想定评估指标脚本
     */
    @ApiModelProperty("想定评估指标脚本")
    private List<String> scenarioEvalIndexesScript;
}