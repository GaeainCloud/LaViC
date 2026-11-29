package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * MissionableDynamic
 * Agent的路径由给定的路径点引导确定，此类动力学的运行是诸多重要的航空器重要任务过程需要的动力学。
 * 在体系推演业务中，定义任务是一个连续的路径点，而Agent要在这些连续的任务点上完成一系列的动作操作过程，
 * 例如携带有效载荷提取目标场景信息、例如携带打击载荷实现打击力量投送、例如实现通信中继载荷在任务航点上执行传感器开关等操作。
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("任务动力学")
@JsonIgnoreProperties(ignoreUnknown = true)
public class MissionableDynamic {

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
