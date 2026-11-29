package com.gaea.agent.dto;

import com.gaea.agent.pojo.CognitivePlugin;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Cognitive plugin dto.
 */
@Data
public class CognitivePluginDto {
    /**
     * agentKey
     */
    @ApiModelProperty("agentKey")
    private String agentKey ;

    /**
     * 插件列表
     */
    @ApiModelProperty("插件列表")
    public List<CognitivePlugin> plugins;

//    /**
//     * 插件Key
//     */
//    @ApiModelProperty("插件Key")
//    private String pluginKey;
//
//    /**
//     * 插件名称
//     */
//    @ApiModelProperty("插件名称")
//    private String pluginName;
//
//    /**
//     * 认知关键字
//     */
//    @ApiModelProperty("认知关键字")
//    private String cgntvKeyword;
//
//    /**
//     * 运行时间间隔
//     */
//    @ApiModelProperty("运行时间间隔")
//    private int runningInterval;
}
