package com.gaea.agentpattern.dto;

import com.gaea.simulation.pojo.PatternAgentUpdate;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Running pattern dto.
 */
@Data
public class RunningPatternDto {

    /**
     * 想定指纹
     */
    @ApiModelProperty("想定指纹")
    private String simulationSig;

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
