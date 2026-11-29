package com.gaea.check.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * SharedMemoryInfo
 * <p>
 *
 * @author LRR
 * @since 2025/4/21
 */
@Data
public class SharedMemoryInfo {

    /**
     * 文件系统
     */
    @ApiModelProperty("文件系统")
    private String filesystem;

    /**
     * 总容量
     */
    @ApiModelProperty("总容量")
    private String size;

    /**
     * 已用
     */
    @ApiModelProperty("已用")
    private String used;

    /**
     * 可用
     */
    @ApiModelProperty("可用")
    private String available;

    /**
     * 使用率
     */
    @ApiModelProperty("使用率")
    private String usagePercent;

    /**
     * 挂载点
     */
    @ApiModelProperty("挂载点")
    private String mountedOn;

}
