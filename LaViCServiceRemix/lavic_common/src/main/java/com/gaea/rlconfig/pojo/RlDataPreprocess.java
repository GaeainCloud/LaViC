package com.gaea.rlconfig.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * RlDataPreprocess
 * <p>
 * @author LRR
 * @since 2026/1/20
 */
@Data
public class RlDataPreprocess {
    /**
     * 是否使用归一化
     */
    @ApiModelProperty("是否使用归一化")
    private boolean normalization = true;

    /**
     * 自定义预处理脚本
     */
    @ApiModelProperty("自定义预处理脚本")
    private List<RlDataPreprocessScript> scripts;
}
