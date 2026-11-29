package com.gaea.plugin.pojo.csplugin;

import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;

/**
 * The type Engine.
 */
@Data
@Document(collection = "Engine") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("数据包协议引擎")
public class Engine {

    /**
     * 协议帧的关键字名称
     */
    @ApiModelProperty("协议帧的关键字名称")
    @Id
    private String keyedName;


    /**
     * 同协议帧定义的checksums
     */
    @ApiModelProperty("同协议帧定义的checksums")
    private List<CheckSum> checksums;


    /**
     * 同协议帧定义的enums
     */
    @ApiModelProperty("同协议帧定义的enums")
    private List<Enum>  enums;


    /**
     *   同协议帧定义的fillers
     */
    @ApiModelProperty("同协议帧定义的fillers")
    private List<Filler>  fillers;


    /**
     * 协议长度
     * -1 表示当前的报文协议是变长度协议
     * 如果协议是定长度协议，那么这个参数就是具体的报文协议的长度
     */
    @ApiModelProperty("协议长度")
    private int frameLength;


    /**
     * 协议帧长度描述索引
     * 表示协议帧长度描述字段在报文头部
     */
    @ApiModelProperty("协议帧长度描述索引")
    private List<Integer> frameLengthIndices;


    /**
     * 协议帧模板列表
     */
    @ApiModelProperty("协议帧模板列表")
    private List<FrameTemplate> frameTemplates;



    /**
     * 消息键(msgkey)相对于报文头部的偏移索引
     */
    @ApiModelProperty("消息键(msgkey)相对于报文头部的偏移索引")
    private List<Integer> msgkeyByteIndices;


    /**
     * 消息键相对于报文头部的偏移索引开始索引，注意一个报文协议可能包含多个msgkey部分
     */
    @ApiModelProperty("消息键相对于报文头部的偏移索引开始索引，注意一个报文协议可能包含多个msgkey部分")
    private List<Integer> msgkeyByteStartIndices;


    /**
     * 协议帧的说明
     */
    @ApiModelProperty("协议帧的说明")
    private String note;


    /**
     *  协议帧的参数列表
     */
    @ApiModelProperty("协议帧的参数列表")
    private List<Param> params;


    /**
     * Payload长度描述所在索引
     */
    @ApiModelProperty("Payload长度描述所在索引")
    private List<Integer> payloadLengthIndices;


    /**
     * Payload分布范围索引
     */
    @ApiModelProperty("Payload分布范围索引")
    private List<Integer> payloadRangeIndices;


    /**
     * 上次协议帧引擎生成协议帧
     */
    @ApiModelProperty("上次协议帧引擎生成协议帧")
    private int timeStamp;

}
