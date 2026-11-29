package com.gaea.check.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.ArrayList;
import java.util.List;

/**
 * ServerMetrics
 * <p>
 *
 * @author LRR
 * @since 2025/4/21
 */
@Data
public class ServerMetrics {

    /**
     * 状态
     */
    @ApiModelProperty("是否不足")
    private boolean status = false;


    /**
     * cpu信息
     */
    @ApiModelProperty("cpu信息")
    private CpuInfo cpu;

    /**
     * 内存信息
     */
    @ApiModelProperty("内存信息")
    private MemoryInfo memory;

    /**
     * 磁盘信息
     */
    @ApiModelProperty("磁盘信息")
    private DiskInfo disk;


    /**
     * Lavic相关服务信息
     */
    @ApiModelProperty("Lavic相关服务信息")
    private List<LavicService> lavicServiceInfo;


    /**
     * 警告信息
     */
    @ApiModelProperty("警告信息")
    private List<String> warningInfo = new ArrayList<>();
}
