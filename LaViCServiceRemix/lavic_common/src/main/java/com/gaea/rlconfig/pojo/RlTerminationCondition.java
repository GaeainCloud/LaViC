package com.gaea.rlconfig.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * RlTerminationCondition
 * <p>
 * @author LRR
 * @since 2026/1/20
 */
@Data
public class RlTerminationCondition {
    /**
     * 运行时间超时
     */
    @ApiModelProperty("运行时间超时/秒")
    private Long timeout = 100L;

    /**
     * 运行步数超时
     */
    @ApiModelProperty("运行步数超时")
    private Long totalMaxStep = 1000L;
}
