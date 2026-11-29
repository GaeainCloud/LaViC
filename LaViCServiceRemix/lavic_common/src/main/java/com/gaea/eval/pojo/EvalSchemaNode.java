package com.gaea.eval.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

@Data
public class EvalSchemaNode {

    /**
     * 节点标识
     */
    @ApiModelProperty(value = "节点标识")
    private String esNodeSig;

    /**
     * 节点类型
     */
    @ApiModelProperty(value = "节点类型")
    private String esNodeType;

    /**
     * 节点插件名称
     */
    @ApiModelProperty(value = "节点插件名称")
    private String esNodePluginName;

    /**
     * 节点插件名称国际化
     */
    @ApiModelProperty(value = "节点插件名称国际化")
    private String esNodePluginNameI18n;

    /**
     * 节点插件参数配置
     */
    @ApiModelProperty(value = "节点插件参数配置")
    private String esNodePluginParams;

//    /**
//     * 节点引用
//     */
//    @ApiModelProperty(value = "节点引用")
//    private String esNodeRef;

    /**
     * 上游节点Id列表
     */
    @ApiModelProperty(value = "上游节点Id列表")
    private List<String> esNodeUpstream;

    /**
     * 下游节点Id列表
     */
    @ApiModelProperty(value = "下游节点Id列表")
    private List<String> esNodeDownstream;


    /**
     * 输出数据
     */
    @ApiModelProperty(value = "输出数据")
    private Object esNodeOutput;

}
