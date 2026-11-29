package com.gaea.check.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * CpuInfo
 * <p>
 *
 * @author LRR
 * @since 2025/4/21
 */
@Data
public class CpuInfo {
    /**
     * cpu使用率
     */
    @ApiModelProperty("cpu使用率")
    private String usagePercent;

    /**
     * cpu核心数
     */
    @ApiModelProperty("cpu核心数")
    private int coreCount;
}
