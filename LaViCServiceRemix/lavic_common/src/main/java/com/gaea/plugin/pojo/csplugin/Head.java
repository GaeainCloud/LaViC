package com.gaea.plugin.pojo.csplugin;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Head.
 *
 * @Author lrr
 * @Date 2023 /3/10 23:25
 */
@Data
public class Head {

    /**
     * 端模式
     * 0 - 表示小端模式
     * 1 - 表示大端模式
     */
    @ApiModelProperty("端模式 0 - 表示小端模式 1 - 表示大端模式 ")
    private String endianness;

    /**
     * 描述数据报长度的索引列表
     */
    @ApiModelProperty("描述数据报长度的索引列表")
    private List<Integer> frameLengthIndices;

    /**
     *  数据报头名称
     */
    @ApiModelProperty("数据报头名称")
    private String name;

    /**
     *  数据报头说明
     */
    @ApiModelProperty("数据报头说明")
    private String note;

    /**
     *  数据报头参数列表
     */
    @ApiModelProperty("数据报头参数列表")
    private List<String> parameters;

    /**
     * payload长度索引列表
     */
    @ApiModelProperty("payload长度索引列表")
    private List<Integer> payloadLengthIndices;
}
