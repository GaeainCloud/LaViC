package com.gaea.rlconfig.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * RlObservationSpace
 * 观测空间配置
 * @author LRR
 * @since 2026/1/20
 */
@Data
public class RlObservationSpace {

    /**
     * 实例ID/也可以作为观测空间配置的Id
     */
    @ApiModelProperty("实例ID")
    private String agentId;

    /**
     * proto
     */
    @ApiModelProperty("proto")
    private RlProtobuf proto;

    /**
     * 状态维度自定义代码
     */
    @ApiModelProperty("状态维度自定义代码")
    private List<String> script;

}
