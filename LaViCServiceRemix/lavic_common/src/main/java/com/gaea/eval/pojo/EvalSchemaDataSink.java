package com.gaea.eval.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

@Data
public class EvalSchemaDataSink<I,O> {

    /**
     * 数据处理结束节点唯一指纹
     */
    @ApiModelProperty("数据处理结束节点唯一指纹")
    private String esdsnkSig;


    /**
     * 数据处理结束节点oss key
     */
    @ApiModelProperty("数据处理结束节点oss key")
    private String esdsnkOssKey;

    /**
     * 数据类型
     */
    @ApiModelProperty("数据类型")
    private String esdsnkDataType;

    /**
     * 数据处理结束节点备注
     */
    @ApiModelProperty("数据处理结束节点备注")
    private String esdsnkNote;

    /**
     * 数据处理节点名称
     */
    @ApiModelProperty("数据处理节点名称")
    private String esdsnkName;



    /**
     * 数据处理节点名称国际化
     */
    @ApiModelProperty("数据处理节点名称国际化")
    private String esdsnkNameI18n;


    /**
     * 上游节点Id列表
     */
    @ApiModelProperty("上游节点Id列表")
    private List<String> esdsnkUpIds;

    /**
     * 节点参数
     */
    @ApiModelProperty("节点参数")
    private String esdsnkParams;

    /**
     * 输入数据
     */
    @ApiModelProperty("输入数据")
    private I esdsnkInputData;

    /**
     * 输出数据
     */
    @ApiModelProperty("输出数据")
    private O esdsnkOutputData;
}
