package com.gaea.plugin.pojo.csplugin;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * The type Mask map.
 *
 * @Author lrr
 * @Date 2023 /3/10 18:18
 */
@Data
public class MaskMap {

    /**
     * 掩码映射值
     * 掩码得到结果匹配的整数值
     */
    @ApiModelProperty("掩码映射值")
    private String match;

    /**
     *掩码映射值取值意义
     */
    @ApiModelProperty("掩码映射值取值意义")
    private String note;
}
