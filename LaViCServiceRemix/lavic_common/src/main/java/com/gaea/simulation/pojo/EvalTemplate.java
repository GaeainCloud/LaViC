package com.gaea.simulation.pojo;

import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Eval template.
 */
@Data

public class EvalTemplate {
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
