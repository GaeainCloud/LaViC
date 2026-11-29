package com.gaea.log;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.UUID;

/**
 * DetailRecord
 * <p>
 *
 * @author LRR
 * @since 2025/3/28
 */
@Data
public class DetailRecord {
    //记录Id
    @ApiModelProperty("记录Id")
    private String recordSig = UUID.randomUUID().toString();

    //操作的记录字段
    @ApiModelProperty("操作的记录字段")
    private String recordField;

    //操作的记录字段
    @ApiModelProperty("操作的记录字段中文")
    private String recordFieldI18N;

    //操作记录字段描述
    @ApiModelProperty("操作记录字段描述")
    private String recordFieldDesc;

    //操作原值
    @ApiModelProperty("操作原值")
    private String beforeData;

    //操作后数据
    @ApiModelProperty("操作后数据")
    private String afterData;

    //操作原因
    @ApiModelProperty("操作原因")
    private String reason;
}
