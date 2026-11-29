package com.gaea.plugin.pojo.csplugin;

import com.fasterxml.jackson.annotation.JsonProperty;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Enum.
 *
 * @Author lrr
 * @Date 2023 /3/10 18:14
 */
@Data
public class Enum {


    /**
     * 比特位枚举描述
     */
    @ApiModelProperty("比特位枚举描述")
    private List<Bit> bits;

    /**
     * 是否为位枚举
     */
    @ApiModelProperty("是否为位枚举")
    private boolean byBits;


    /**
     * 默认字段
     * 当前枚举值的默认二进制字段(有些语言不能适配default字段作为json可以，因而使用byDefault跟default字段冗余)
     */
    @ApiModelProperty("默认字段")
    private String byDefault;


    /**
     * 字节枚举描述
     */
    @ApiModelProperty("字节枚举描述")
    private List<Byte> bytes=null;


    /**
     * 默认字段
     */
    @ApiModelProperty("默认字段")
    @JsonProperty("default")
    private String defaults;

    /**
     * 枚举名称
     */
    @ApiModelProperty("枚举名称")
    private String name;

    /**
     * 枚举说明
     */
    @ApiModelProperty("枚举说明")
    private String note;

    /**
     * 宽度
     */
    @ApiModelProperty("宽度")
    private String width;
}
