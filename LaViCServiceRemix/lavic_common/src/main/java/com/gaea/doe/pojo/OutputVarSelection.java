package com.gaea.doe.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * The type Output var selection.
 */
@Data
public class OutputVarSelection {
    /**
     * 参数选择指纹
     */
    @ApiModelProperty("参数选择指纹")
    private String varSelectionSig;

    /**
     * 智能体参数类型
     */
    @ApiModelProperty("智能体参数类型")
    private String agentVarType;

    /**
     * 参数名称
     */
    @ApiModelProperty("参数名称")
    private String paramName;

    /**
     * 参数路径
     */
    @ApiModelProperty("参数路径")
    private String paramPath;

    /**
     * 是否激活
     */
    @ApiModelProperty("是否激活")
    private boolean active;

    /**
     * 采样下限
     */
    @ApiModelProperty("采样下限")
    private Integer samplingBottom;

    /**
     * 采样上限
     */
    @ApiModelProperty("采样上限")
    private Integer samplingTop;

    /**
     * 采样分布
     */
    @ApiModelProperty("采样分布")
    private String samplingDist;
}
