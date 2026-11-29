package com.gaea.plugin.pojo.csplugin;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Payload.
 *
 * @Author lrr
 * @Date 2023 /3/10 23:25
 */
@Data
public class Payload {

    /**
     * payload选出条件
     */
    @ApiModelProperty("payload选出条件")
    private List<Condition> conditions;

    /**
     * 报文发送方向
     */
    @ApiModelProperty("报文发送方向")
    private String direction;

    /**
     * 端模式
     * 0 - 表示小端模式
     * 1 - 表示大端模式
     */
    @ApiModelProperty("端模式 0 - 表示小端模式 1 - 表示大端模式 ")
    private String endianness;

    /**
     * 边长度填充器名称列表
     */
    @ApiModelProperty("边长度填充器名称列表")
    private List<String> fillers;

    /**
     * 热参数名称
     */
    @ApiModelProperty("热参数名称")
    private String hotParamName;

    /**
     * payload的名称
     */
    @ApiModelProperty("payload的名称")
    private String name;

    /**
     * payload的说明
     */
    @ApiModelProperty("payload的说明")
    private String note;

    /**
     *  payload的参数列表
     */
    @ApiModelProperty("payload的参数列表")
    private List<String> parameters;

    /**
     * 糖堆
     */
    @ApiModelProperty("糖堆")
    private List<String> sugarpiles;
}
