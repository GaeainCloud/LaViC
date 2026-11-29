package com.gaea.check.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * DiskInfo
 * <p>
 *
 * @author LRR
 * @since 2025/4/21
 */
@Data
public class DiskInfo {
    /**
     * 磁盘使用率
     */
    @ApiModelProperty("磁盘使用率")
    private String  usagePercent;

    /**
     * 总磁盘
     */
    @ApiModelProperty("总磁盘")
    private String totalGB;

    /**
     * 已使用磁盘
     */
    @ApiModelProperty("已使用磁盘")
    private String usedGB;

    /**
     * 可用磁盘
     */
    @ApiModelProperty("可用磁盘")
    private String availableGB;
}
