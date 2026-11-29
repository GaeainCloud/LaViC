package com.gaea.simulation.pojo;


import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.List;

/**
 * The type Running pattern.
 *
 * @Author lrr
 * @Date 2024 /1/27 18:10 体系推演对象中的运行样式
 */
@Data
@ApiModel("体系推演对象中的运行样式")
@JsonIgnoreProperties(ignoreUnknown = true)
@AllArgsConstructor
@NoArgsConstructor
public class RunningPattern {

    /**
     * 引用的库中已有的运行样式的指纹，运行样式假删除保证后续的运行样式可以复用使用
     */
    @ApiModelProperty("引用的库中已有的运行样式的指纹，运行样式假删除保证后续的运行样式可以复用使用")
    private String patternSigRef;

    /**
     * 在引用的原有的运行样式上进行的agent配置更改
     */
    @ApiModelProperty("在引用的原有的运行样式的上进行的agent配置更改")
    private List<PatternAgentUpdate> patternAgentUpdates;
}
