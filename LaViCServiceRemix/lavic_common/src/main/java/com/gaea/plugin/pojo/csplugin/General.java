package com.gaea.plugin.pojo.csplugin;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type General.
 *
 * @Author lrr
 * @Date 2023 /3/10 23:51
 */
@Data
public class General {

    /**
     * 校验插件配置列表
     * 一个数据报协议定义中，可能会存在多个校验算法，这些校验算法的使用都需要进行下面的配置
     */
    @ApiModelProperty("校验插件配置列表")
    private List<CheckSum> checksums;

    /**
     * 边长度报文填充器
     */
    @ApiModelProperty("边长度报文填充器")
    private List<Filler> fillers;

    /**
     * 数据报是否定长度
     */
    @ApiModelProperty("数据报是否定长度")
    private int frameLengthFixed;

    /**
     * 数据报协议名称  唯一值
     */
    @ApiModelProperty("数据报协议名称")
    private String name;

    /**
     * 数据报协议说明
     */
    @ApiModelProperty("数据报协议说明")
    private String note;

    /**
     * payload范围索引
     */
    @ApiModelProperty("payload范围索引")
    private List<Integer> payloadRangeIndices;

    /**
     * 内部的唯一值
     */
    @ApiModelProperty("内部的唯一值")
    private String signature;

    /**
     * msgkey索引枚举
     * 消息建枚举索引列表，这些索引一定是在整个数据报协议中是非常稳定的，只要消息包可以拆出，那么就可以确定数据报协议消息键
     */
    @ApiModelProperty("msgkey索引枚举")
    private List<Integer> stableParamStartByteIndices;
}
