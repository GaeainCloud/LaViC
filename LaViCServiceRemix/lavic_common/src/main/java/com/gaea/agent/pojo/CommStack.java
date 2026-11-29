package com.gaea.agent.pojo;


import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.index.Indexed;

import java.util.List;

/**
 * CommStack
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("仿真模型的通信协议")
@JsonIgnoreProperties(ignoreUnknown = true)
public class CommStack {

    /**
     * 协议的唯一指纹
     */
    @ApiModelProperty("协议的唯一指纹")
    private String commStackKey = "cs_" + SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 物理配置
     * 物理配置参数，只有符合物理配置的两个COMM类型，方能打通通信
     */
    @ApiModelProperty("物理配置")
    private Physics physics;


    /**
     * 物理配置
     */
    @ApiModelProperty("物理配置")
    private int phyconf = 1 ;



    /**
     * 刺探标记
     */
    @ApiModelProperty("刺探标记")
    private boolean espionage;

    /**
     * 协议栈用途  唯一的
     */
    @ApiModelProperty("协议栈用途")
    @Indexed(unique = true)
    private String usage;

    /**
     * 参考协议映射列表
     */
    @ApiModelProperty("参考协议映射列表")
    private List<RefFrameMapping> refFrameMappings;

    /**
     * 绑定动作列表
     * 可以将收到的报文协议，触发到Agent中的一个动作上
     */
    @ApiModelProperty("绑定动作列表")
    private List<BindAction> bindActions;

    /**
     * 协议插件列表
     */
    @ApiModelProperty("协议插件列表")
    private List<CommStackLayer> comStackLayers;

    /**
     * 协议栈层级信息测量提取
     * 备用，用于评价通信协议栈的性能
     */
    @ApiModelProperty("协议栈层级信息测量提取")
    private LayerMetric layerMetrics;

}

