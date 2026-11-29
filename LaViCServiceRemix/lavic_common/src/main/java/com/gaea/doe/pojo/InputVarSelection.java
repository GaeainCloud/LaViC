package com.gaea.doe.pojo;

import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * The type Input var selection.
 */
@Data
public class InputVarSelection {

    /**
     * 参数选择指纹
     */
    @ApiModelProperty("参数选择指纹")
    private String varSelectionSig = "varsel_" + SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 智能体参数类型
     */
    @ApiModelProperty("智能体参数类型")
    private String agentVarType;

    /**
     * 参数名称
     */
    @ApiModelProperty("参数名称")
    private String paramName ="";

    /**
     * 参数路径
     */
    @ApiModelProperty("参数路径")
    private String paramPath;

    /**
     * 是否激活
     */
    @ApiModelProperty("是否激活")
    private boolean active = true;

    /**
     * 采样下限
     */
    @ApiModelProperty("采样下限")
    private Double samplingBottom = 0.0;

    /**
     * 采样上限
     */
    @ApiModelProperty("采样上限")
    private Double samplingTop = 1.0;

    /**
     * 采样分布
     */
    @ApiModelProperty("采样分布")
    private String samplingDist;
}
