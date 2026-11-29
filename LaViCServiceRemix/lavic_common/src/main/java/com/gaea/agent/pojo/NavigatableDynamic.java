package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * NavigatableDynamic
 * Agent的路径由导航算法确定，随着传感器回传的目标位置的实时变化引发当前的Agent的位置姿态相应发生变化。
 * 常用的导航制导动力学算法有单纯导航（PureNav，Pure Navigation算法）、比例导航（ProNav，Proportional Navigation算法）等，随着动力学数量的增加，用户可在动力学模块中选择动力学类型；
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("制导动力学")
@JsonIgnoreProperties(ignoreUnknown = true)
public class NavigatableDynamic {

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

