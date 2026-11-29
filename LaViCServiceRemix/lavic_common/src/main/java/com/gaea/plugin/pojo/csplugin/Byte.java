package com.gaea.plugin.pojo.csplugin;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * 通信协议下的字节信息
 * @Author lrr
 * @Date 2023 /3/10 18:12
 */
@Data
public class Byte {

    /**
     * 字节枚举的枚举值
     */
    @ApiModelProperty("字节枚举的枚举值")
    private String bytes;

    /**
     * 字节枚举分类
     */
    @ApiModelProperty("字节枚举分类")
    private String category;

    /**
     * 字节枚举描述
     */
    @ApiModelProperty("字节枚举描述")
    private String note;
}
