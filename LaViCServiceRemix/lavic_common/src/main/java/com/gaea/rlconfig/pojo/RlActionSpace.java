package com.gaea.rlconfig.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * RlActionSpace
 * <p>
 * @author LRR
 * @since 2026/1/20
 */
@Data
public class RlActionSpace {
    /**
     * 实例ID
     */
    @ApiModelProperty("实例ID")
    private String agentId;

    /**
     * 实例下的动作
     */
    @ApiModelProperty("实例下的动作")
    private List<RlActionVar> parameters;

    /**
     * 动作后处理脚本
     */
    @ApiModelProperty("动作后处理脚本")
    private List<String> afterScript;
}
