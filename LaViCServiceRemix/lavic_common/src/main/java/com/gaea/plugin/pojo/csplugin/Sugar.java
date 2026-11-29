package com.gaea.plugin.pojo.csplugin;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;


/**
 * The type Sugar.
 *
 * @Author lrr
 * @Date 2023 /3/11 0:05
 */
@Data
public class Sugar {

    /**
     * 全局序号生成
     * 如果类型是参数糖类型type = ParamSugarSeq(1)，使用全局单例方式构建序号，否则使用当前sugar本地的序号
     */
    @ApiModelProperty("全局序号生成")
    private Boolean gseq;

    /**
     * 乘数
     * 糖化参数输入后，需要与乘数相乘后，再写入报文
     */
    @ApiModelProperty("乘数")
    private Integer multiplier;

    /**
     * 说明
     */
    @ApiModelProperty("参数糖说明")
    private String note;

    /**
     * 参数名称
     */
    @ApiModelProperty("参数名称")
    private String paramName;

    /**
     * JSON Schema
     */
    @ApiModelProperty("JSON Schema")
    private Schema schema;

    /**
     * JSON Schema字串
     */
    @ApiModelProperty("JSON Schema字串")
    private String schemajos;

    /**
     * 参数糖功能类型
     * ParamSugarDummy =   0,  // 哑糖，对原始参数不做任何操作，保持原始参数的默认值
     *     ParamSugarSeq =     1,  // 序号糖，调用全局序号单件模式，获得全局循环递增序列号的参数糖
     *     ParamSugarConst =   2,  // 常数糖，一般用于选定了某个枚举值后强行赋值给参数的参数糖
     *     ParamSugarUser =    3   // 用户糖，需要用户输入的参数糖
     */
    @ApiModelProperty("参数糖功能类型")
    private Integer type;

    /**
     * 参数扩展值(备用)
     */
    @ApiModelProperty("参数扩展值(备用)")
    private String valueExtra;

    /**
     * 参数糖值类型
     * SugarValueUndefined = 0,
     *     SugarValueString = 1
     *     SugarValueInteger = 2
     *     SugarValueNumber = 3
     *     SugarValueHexVar = 4
     */
    @ApiModelProperty("参数糖值类型")
    private Integer valueType;
}
