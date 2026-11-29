package com.gaea.plugin.dto;


import com.gaea.plugin.pojo.csplugin.Param;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * The type Param seq dto.
 */
@Data
public class ParamSeqDto {

    /**
     * 在当前msgkey下的字节索引，从报文头开始数到第几个字节是当前参数
     */
    @ApiModelProperty("在当前msgkey下的字节索引")
    private Integer byteIdx;

    /**
     * 参数名称
     */
    @ApiModelProperty("参数名称")
    private String name;

    /**
     * 参数详情
     */
    @ApiModelProperty("参数详情")
    private Param param;

    /**
     * 在当前msgkey下的参数索引，从报文头开始数到第几个参数是当前参数
     */
    @ApiModelProperty("在当前msgkey下的参数索引")
    private Integer paramIdx;
}
