package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * RefFrameMapping
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("仿真模型的参考协议映射")
@JsonIgnoreProperties(ignoreUnknown = true)
public class RefFrameMapping {

    /**
     * 参考协议帧引擎
     */
    @ApiModelProperty("参考协议帧引擎")
    private String refFrameEngine ="";

    /**
     * 消息键
     */
    @ApiModelProperty("消息键")
    private String refFrameMsgkey ="";

    /**
     * 协议帧与状态池参数的映射关系
     */
    @ApiModelProperty("协议帧与状态池参数的映射关系")
    private List<Mapping> mappings;

}
