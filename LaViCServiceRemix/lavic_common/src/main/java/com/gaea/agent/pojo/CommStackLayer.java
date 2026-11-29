package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;

import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * CommStackLayer
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@JsonIgnoreProperties(ignoreUnknown = true)
@ApiModel("仿真模型的协议插件")
public class CommStackLayer {
    /**
     * 协议插件Key
     */
    @ApiModelProperty(value = "协议插件Key")
    private String layerSignature = "plugin_"+ SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 协议插件名称
     * 注意协议帧插件名称要满足app2datalink的顺序，可以在同一级别有两个及以上的协议帧，例如典型的四层协议栈是：
     * AppPlugin1
     * TransferPlugin1
     * NetworkPlugin1
     * DataLinkPlugin1
     * 也可以在同一个级别上有多个插件例如，有两个应用层的协议插件：
     * AppPlugin1
     * AppPlugin1
     * TransferPlugin1
     * NetworkPlugin1
     * DataLinkPlugin1
     */
    @ApiModelProperty("协议插件名称")
    private String pluginName;

    /**
     *  协议插件设置
     *  这个字段暂时不需要，暂时不发
     */
    @ApiModelProperty("协议插件设置")
    private String pluginSettings = "";
}

