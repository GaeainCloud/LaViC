package com.gaea.check.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * MemoryInfo
 * <p>
 *
 * @author LRR
 * @since 2025/4/21
 */
@Data
public class MemoryInfo {
    /**
     * 内存使用率
     */
    @ApiModelProperty("内存使用率")
    private String usagePercent;

    /**
     * 总内存
     */
    @ApiModelProperty("总内存")
    private String totalGB;

    /**
     * 已使用内存
     */
    @ApiModelProperty("已使用内存")
    private String usedGB;

    /**
     * 可用内存
     */
    @ApiModelProperty("可用内存")
    private String availableGB;

    /**
     * 缓冲和缓存
     */
    @ApiModelProperty("缓存")
    private String buffCacheGB;
}
