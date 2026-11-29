package com.gaea.simulation.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Pattern agent update.
 *
 * @Author lrr
 * @Date 2024 /1/27 18:11
 */
@Data
@ApiModel("体系推演对象中某一运行样式下的实例")
@JsonIgnoreProperties(ignoreUnknown = true)
public class PatternAgentUpdate {

    /**
     *  要修改的运行样式中的AgentInstId
     */
    @ApiModelProperty("要修改的运行样式中的AgentInstId")
    private String patternAgentInstId;

    /**
     * 在指定的AgentInstId修改运行的航路点，可能指定新的航路点或者对原来的航路点做一些变动修改
     */
    @ApiModelProperty("在指定的AgentInstId修改运行的航路点，可能指定新的航路点或者对原来的航路点做一些变动")
    private List<String> patternAgentInstWaypoints;

    /**
     * 调整运行样式引入后更新方位角
     */
    @ApiModelProperty("调整运行样式引入后更新方位角")
    private Double patternAgentAzimuth;
}
