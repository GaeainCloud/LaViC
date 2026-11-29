package com.gaea.plugin.pojo.csplugin;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Bit.
 *
 * @Author lrr
 * @Date 2023 /3/10 18:17
 */
@Data
public class Bit {

    /**
     * 位枚举掩码
     * 通过位枚举掩码可以从二进制报文中提取得到配置值
     */
    @ApiModelProperty("位枚举掩码")
    private String bitmask;

    /**
     * 位枚举分类
     */
    @ApiModelProperty("位枚举分类")
    private String category;

    /**
     * 掩码映射
     */
    @ApiModelProperty("掩码映射")
    private List<MaskMap> mask_map;

    /**
     *是 否使用任意匹配
     */
    @ApiModelProperty("是否使用任意匹配")
    private String useAnyMatch;
}
