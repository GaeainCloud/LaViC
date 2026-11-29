package com.gaea.agent.pojo;


import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * CognitivePlugin
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("仿真模型的认知模型")
@JsonIgnoreProperties(ignoreUnknown = true)
public class CognitivePlugin {
    /**
     * 插件Key
     */
    @ApiModelProperty("插件Key")
    private String pluginKey = "plugin_" + SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 插件名称
     */
    @ApiModelProperty("插件名称")
    private String pluginName;

    /**
     * 认知关键字
     */
    @ApiModelProperty("认知关键字")
    public String cgntvKeyword;

    /**
     * 运行时间间隔
     */
    @ApiModelProperty("运行时间间隔")
    private int runningInterval;
}
