package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * Mapping
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("仿真模型的参数映射")
@JsonIgnoreProperties(ignoreUnknown = true)
public class Mapping {

    /**
     *  变量关键字
     */
    @ApiModelProperty("参数关键字")
    private String varKeyword;

    /**
     * 协议帧中的参数名称
     */
    @ApiModelProperty("协议帧中的参数名称")
    private String frameParamName;

    /**
     * 协议帧中的参数序号
     */
    @ApiModelProperty("协议帧中的参数序号")
    private int varArrayIndex = 0;

}