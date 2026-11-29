package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * FreelanceableDynamic
 * Agent的路径由一个初速度确定的自由抛体运动确定。
 * 一些装备的数理运动过程是通过自由落体释放来实现的，例如投弹过程初始阶段、跳雷弹跳初始阶段、潜射弹主推出水后切换动力阶段等。
 * 一个装备Agent数理模型动力学可以包含有多个自由抛物释放动力学，通过底层插件实现自由抛物动力学推进
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("仿真模型的抛体动力学配置")
@JsonIgnoreProperties(ignoreUnknown = true)
public class FreelanceableDynamic {
    /**
     * 动力学标识名称
     */
    @ApiModelProperty("动力学标识名称")
    private String dynPluginName = "";

    /**
     * 动力学实例名称
     */
    @ApiModelProperty("动力学实例名称")
    public String dynKeyword  = "";

    /**
     * 动力学是否为默认
     */
    @ApiModelProperty("动力学是否为默认")
    private boolean dynAsDefault  = false;

    /**
     * 初始路径
     */
    @ApiModelProperty("初始路径")
    private String initPathName   = "";

    /**
     * 动力学配置
     */
    @ApiModelProperty("动力学配置")
    private DynSetting dynSettings;
}
