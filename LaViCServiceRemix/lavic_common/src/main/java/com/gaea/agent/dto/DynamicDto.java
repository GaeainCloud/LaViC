package com.gaea.agent.dto;

import com.gaea.agent.pojo.DynSetting;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * DynamicDto
 * <p>
 * @author LRR
 * @since 2025/5/21
 */
@Data
public class DynamicDto {
    /**
     * agentKey
     */
    private String agentKey;


    /**
     * 动力学类型:
     * 位置动力学
     * 抛体动力学
     * 制导动力学
     * 任务动力学
     */
    @ApiModelProperty("动力学类型")
    private String dynType;


    /**
     * 动力学标识名称
     */
    @ApiModelProperty("动力学标识名称")
    private String dynPluginName = "";

    /**
     * 动力学实例名称
     */
    @ApiModelProperty("动力学实例名称")
    public String dynKeyword = "";

    /**
     * 动力学是否为默认
     */
    @ApiModelProperty("动力学是否为默认")
    private boolean dynAsDefault = false;

    /**
     * 动力学配置
     */
    @ApiModelProperty("动力学配置")
    private DynSetting dynSettings;
}
