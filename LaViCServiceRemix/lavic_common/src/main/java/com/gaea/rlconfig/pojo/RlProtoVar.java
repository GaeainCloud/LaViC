package com.gaea.rlconfig.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * RlProtoVar
 * <p>
 * @author LRR
 * @since 2026/1/20
 */
@Data
public class RlProtoVar {
    /**
     * 参数名称
     */
    @ApiModelProperty("参数名称")
    private String varName;

    /**
     * 参数类型
     */
    @ApiModelProperty("参数类型")
    private String varType;

    /**
     * 参数描述
     */
    @ApiModelProperty("参数描述")
    private String vatDesc;
}
