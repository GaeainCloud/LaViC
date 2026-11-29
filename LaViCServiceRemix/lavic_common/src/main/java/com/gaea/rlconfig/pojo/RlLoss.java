package com.gaea.rlconfig.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * RlLoss
 * <p>
 * @author LRR
 * @since 2026/1/20
 */
@Data
public class RlLoss {
    /**
     * 步长
     */
    @ApiModelProperty("步长")
    private int step;

    /**
     * loss函数的值
     */
    @ApiModelProperty("loss函数的值")
    private double value;
}
