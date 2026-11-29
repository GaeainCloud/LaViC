package com.gaea.eval.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

@Data
public class EvalSchemaDataSource<I,O> {


    /**
     * 节点插件配置唯一指纹
     */
    @ApiModelProperty("节点插件配置唯一指纹")
    private String esdsrcSig;

    /**
     * 数据源osskey
     */
    @ApiModelProperty("数据源osskey")
    private String esdsrcOssKey;

    /**
     * 数据源本地储存目录
     */
    @ApiModelProperty("数据源本地储存目录")
    private String esdsrcLocalDir;

    /**
     * 数据源类型
     */
    @ApiModelProperty("数据源类型")
    private String esdsrcType;


    /**
     * 数据源节点名称
     */
    @ApiModelProperty("数据源节点名称")
    private String esdsrcNodeName;


    /**
     * 数据源节点名称国际化
     */
    @ApiModelProperty("数据源节点名称国际化")
    private String esdsrcNodeNameI18n;


    /**
     * 数据源备注
     */
    @ApiModelProperty("数据源备注")
    private String esdsrcNote;

    /**
     * 下游节点ID列表
     */
    @ApiModelProperty("下游节点ID列表")
    private List<String> esdsrcDownNodeIds;


    /**
     * 数据源节点参数配置
     */
    @ApiModelProperty("数据源节点参数配置")
    private String esdsrcNodeParams;

    /**
     * 输入数据
     */
    @ApiModelProperty("输入数据")
    private String esdsrcInputData;


    /**
     * 输出数据
     */
    @ApiModelProperty("输出数据")
    private O esdsrcOutputData;
}
