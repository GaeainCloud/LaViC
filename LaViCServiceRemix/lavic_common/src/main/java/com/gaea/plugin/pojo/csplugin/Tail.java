package com.gaea.plugin.pojo.csplugin;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Tail.
 *
 * @Author lrr
 * @Date 2023 /3/10 23:26
 */
@Data
public class Tail {

    /**
     * 端模式
     */
    @ApiModelProperty("端模式")
    private String endianness;

    /**
     * tail名称
     */
    @ApiModelProperty("tail名称")
    private String name;

    /***
     *  tail说明
     */
    @ApiModelProperty("tail说明")
    private String note;

    /**
     * 参数列表
     */
    @ApiModelProperty("参数列表")
    private List<String> parameters;
}
