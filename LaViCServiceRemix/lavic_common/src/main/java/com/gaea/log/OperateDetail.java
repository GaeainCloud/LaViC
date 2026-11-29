package com.gaea.log;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * OperateDetail
 * <p>
 *
 * @author LRR
 * @since 2025/3/28
 */
@Data
public class OperateDetail {
    // 操作模块
    @ApiModelProperty("操作模块")
    private String detailModule;

    // 操作对象Id
    @ApiModelProperty("操作对象Id")
    private String detailObjectId;

    // 操作对象名称
    @ApiModelProperty("操作对象名称")
    private String detailObjectName;

    //操作记录
    @ApiModelProperty("操作记录")
    private List<DetailRecord> detailRecords;

}
