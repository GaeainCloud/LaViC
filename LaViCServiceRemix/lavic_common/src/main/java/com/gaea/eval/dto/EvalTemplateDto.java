package com.gaea.eval.dto;


import com.gaea.cmo.util.SnowflakeIdGenerator;
import com.gaea.simulation.pojo.ScenarioEvalIndex;
import com.gaea.simulation.pojo.SpecificAgentInstance;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Eval template dto.
 */
@Data
public class EvalTemplateDto {
    /**
     * 想定ID
     */
    @ApiModelProperty("想定ID")
    private String scenarioSig;


    /**
     * 评估模板指纹
     */
    @ApiModelProperty("评估模板指纹")
    private String evalTemplateSig = "evalTemplate_"+ SnowflakeIdGenerator.getInstance().nextId();

    /**
     * 评估模板名称
     */
    @ApiModelProperty("评估模板名称")
    private String evalTemplateName;

    /**
     * 评估模板名称中文
     */
    @ApiModelProperty("评估模板名称中文")
    private String evalTemplateNameI18n;

    /**
     * 特定Agent实例ID
     */
    @ApiModelProperty("特定Agent实例ID")
    private List<SpecificAgentInstance> specificAgentInstances;

    /**
     * 想定评估指标列表
     */
    @ApiModelProperty("想定评估指标列表")
    private List<ScenarioEvalIndex> scenarioEvalIndexes;
}
