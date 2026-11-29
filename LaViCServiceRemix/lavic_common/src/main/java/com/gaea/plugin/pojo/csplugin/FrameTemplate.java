package com.gaea.plugin.pojo.csplugin;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Frame template.
 */
@Data
public class FrameTemplate {

    /**
     * 消息键
     */
    @ApiModelProperty("消息键")
    private String msgkey;

    /**
     * 消息键下的变长度报文填充器
     * 填充器名称列表
     */
    @ApiModelProperty("消息键下的变长度报文填充器")
    private List<Object> msgkeyFillers;

    /**
     * 消息键说明
     */
    @ApiModelProperty("消息键说明")
    private String msgkeyNote;

    /**
     * 消息键组成成分列表
     */
    @ApiModelProperty("消息键组成成分列表")
    private List<String> msgkeyParts;

    /**
     * 参数列表
     */
    @ApiModelProperty("参数列表")
    private List<ParamSeq> paramseq;
}
