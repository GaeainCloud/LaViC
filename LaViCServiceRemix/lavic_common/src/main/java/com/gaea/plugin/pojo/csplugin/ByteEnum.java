package com.gaea.plugin.pojo.csplugin;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * The type Byte enum.
 *
 * @Author lrr
 * @Date 2023 /3/11 0:01
 */
@Data
public class ByteEnum {
    /**
     * enum引用
     * 用于引用一个枚举参数的名字
     */
    @ApiModelProperty("enum引用 用于引用一个枚举参数的名字")
    private String name;
}
