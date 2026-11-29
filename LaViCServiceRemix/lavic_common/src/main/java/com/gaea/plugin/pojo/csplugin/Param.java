package com.gaea.plugin.pojo.csplugin;


import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * The type Param.
 *
 * @Author lrr
 * @Date 2023 /3/11 0:01
 */
@Data
public class Param {

    /**
     * 校验插件配置列表
     */
    @ApiModelProperty("校验插件配置列表")
    private ByteEnum byteEnums;

    /**
     * 默认参数
     */
    @ApiModelProperty("默认参数")
    private String defval;

    /**
     * 动态有效参数
     * 变动有效参数，报文中这个字段二进制发生变化，才视为有效变动，可以用来判断是否有必要将报文播放出去
     */
    @ApiModelProperty("动态有效参数")
    private Boolean dynamicSignificant;

    /**
     * 端模式
     * 校验算法计算得到结果后是否要设定端模式
     * 0 - 小端模式
     * 1 - 大端模式
     */
    @ApiModelProperty("端模式")
    private Integer endianness;

    /**
     * 参数名称
     */
    @ApiModelProperty("参数名称")
    private String name;

    /**
     * 导出参数名称
     */
    @ApiModelProperty("导出参数名称")
    private String nameexport;

    /**
     * 说明
     */
    @ApiModelProperty("说明")
    private String note;

    /**
     * 序号
     */
    @ApiModelProperty("序号")
    private Integer order;

    /**
     * 放缩 （废弃）
     */
    @ApiModelProperty("放缩")
    private Integer scale;

    /**
     * JSON Schema校验
     */
    @ApiModelProperty("JSON Schema校验")
    private Schema schema;

    /**
     * JSON Schema的字串
     */
    @ApiModelProperty("JSON Schema的字串")
    private String schemajos;

    /**
     * 参数糖
     */
    @ApiModelProperty("参数糖")
    private Sugar sugar;

    /**
     *  参数类型
     *  ParamDataUINT8 = 0,
     *     ParamDataINT8 = 1,
     *     ParamDataVARIANT8 = 2,
     *     ParamDataUINT16 = 3,
     *     ParamDataINT16 = 4,
     *     ParamDataVARIANT16 = 5,
     *     ParamDataVARIANT24 = 6,
     *     ParamDataULONG32 = 7,
     *     ParamDataLONG32 = 8,
     *     ParamDataFLOAT32 = 9,
     *     ParamDataVARIANT32 = 10,
     *     ParamDataVARIANT40 = 11,
     *     ParamDataVARIANT48 = 12,
     *     ParamDataVARIANT56 = 13,
     *     ParamDataLONGLONG64 = 14,
     *     ParamDataULONGLONG64 = 15,
     *     ParamDataDOUBLE64 = 16,
     *     ParamDataVARIANT64 = 17,
     *     ParamDataVARIANT72 = 18,
     *     ParamDataVARIANT80 = 19,
     *     ParamDataVARIANT128 = 20,
     *     ParamDataVARIANT256 = 21,
     *     ParamDataVARIANT512 = 22,
     *
     *     ParamDataReserve16Bytes = 23,  // 占位类型
     *     ParamDataReserve32Bytes = 24,  // 占位类型
     *     ParamDataReserve64Bytes = 25,  // 占位类型
     *     ParamDataReserve128Bytes = 26, // 占位类型
     *     ParamDataReserve256Bytes = 27, // 占位类型
     *     ParamDataReserve512Bytes = 28, // 占位类型
     *
     *     ParamData010xBytes  = 100,
     *     ParamData020xBytes  = 200,
     *     ParamData030xBytes  = 300,
     *     ParamData040xBytes  = 400,
     *     ParamData050xBytes  = 500,
     *     ParamData060xBytes  = 600,
     *     ParamData070xBytes  = 700,
     *     ParamData080xBytes  = 800,
     *     ParamData090xBytes  = 900,
     *     ParamData100xBytes  = 1000,
     *
     *     ParamDataConstantBytes = 9999998,   // 变长度字节
     *     ParamDataVariantSize = 9999999      // 变长度类型
     */
    @ApiModelProperty("参数类型")
    private String type;

    /**
     * 计量单位
     */
    @ApiModelProperty("计量单位")
    private String unit;

    /**
     * 参数宽度
     * 根据选择的上述类型的不同，width会不同，注意如果参数是边长度类型，那么width会等于-1
     */
    @ApiModelProperty("参数宽度")
    private Integer width;
}
