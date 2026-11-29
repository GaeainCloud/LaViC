package com.gaea.plugin.pojo.csplugin;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Filter.
 *
 * @Author lrr
 * @Date 2023 /3/10 23:55
 */
@Data
public class Filter {

    /**
     * 填充器辅助参数列表
     */
    @ApiModelProperty("填充器辅助参数列表")
    private List<String> fillerAuxParams;

    /**
     * 填充器的线索参数
     * 线索参数用于计算总长度、重复循环节之类
     * filler_hint_param_type_ 是 FillerHintFramaParam类型时
     *      * 标定报文长度的变量名称，此名称对应变量必须是正整数类型
     *      * 重复次数标定变量名称，此名称必须是正整数类型
     *      * filler_hint_param_type_ 是 FillerHintConstCycle类型时
     *      * 参数中直接存储了重复循环段的重复次数
     */
    @ApiModelProperty("填充器的线索参数")
    private String fillerHintParam;

    /**
     * 填充器线索参数的类型
     * 线索参数可能是
     * FillerHintFramaParam = 0, // hint parameter is PARAM_XXX in frame def/engine
     *     FillerHintConstCycle = 1  // hint parameter is constant cycle integer
     */
    @ApiModelProperty("填充器线索参数的类型")
    private Integer fillerHintParamType;

    /**
     * 填充器线索参数类型
     */
    @ApiModelProperty("填充器线索参数类型")
    private String fillerName;

    /**
     * 填充器目标参数
     */
    @ApiModelProperty("填充器目标参数")
    private String fillerTargetParam;

    /**
     * 填充器类型
     * FillerRepeater = 0,       // 指定一定的重复循环节不断重复一组参数
     *     FillerInferrerGeneral = 1 // 一直总长度和已占用长度，推断剩下参数的长度
     */
    @ApiModelProperty("填充器类型")
    private Integer fillerType;
}
