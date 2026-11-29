package com.gaea.plugin.pojo.csplugin;

import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;

/**
 * The type Frame definition.
 *
 * @Author lrr
 * @Date 2023 /3/15 10:31
 */
@Data
@Document(collection = "Frame") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("通信协议")
public class FrameDefinition {

    /**
     * 唯一值
     */
    @ApiModelProperty("唯一值")
    @Id
    private String frameKey;


    /**
     * 枚举字段
     */
    @ApiModelProperty("枚举字段")
    private List<Enum> enums;


    /**
     * 数据报
     */
    @ApiModelProperty("数据报")
    private Frame frame;

    /**
     * 通用字段
     */
    @ApiModelProperty("通用字段")
    private General general;

    /**
     * 参数
     */
    @ApiModelProperty("参数")
    private List<Param> params;

    /**
     * 白名单
     */
    @ApiModelProperty("白名单")
    private List<String> whitelist;


}
