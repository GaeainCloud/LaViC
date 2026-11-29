package com.gaea.agent.dto;


import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

/**
 * The type Time space mark dto.
 */
@Data
@NoArgsConstructor
@AllArgsConstructor
public class TimeSpaceMarkDto {
    /**
     * agentKey
     */
    @ApiModelProperty("agentKey")
    private String agentKey;

    /**
     * 时空标注键
     */
    @ApiModelProperty("时空标注键")
    private String tsmarkKey = "tsmark_" + SnowflakeIdGenerator.getInstance().nextId();

    /**
     * 时空标注关键字
     */
    @ApiModelProperty("时空标注关键字")
    private String tsmarkKeyword;

    /**
     * 时空标注所呈现的GeoJSON数据
     * GeoJSON以字符串方式存储，可以被动作或OODA脚本访问，并通过函数agent_tsmark函数修改值，以呈现不同的界面显示
     */
    @ApiModelProperty("时空标注名称")
    private String tsmarkGeojson;

    /**
     * 时空标注名称
     */
    @ApiModelProperty("时空标注名称")
    private String tsmarkName;

    /**
     *时空标注名称翻译（中文）
     */
    @ApiModelProperty("时空标注名称翻译（中文）")
    private String tsmarkNameI18n;

    /**
     * 时空标注的自然语言描述
     */
    @ApiModelProperty("时空标注的自然语言描述")
    private String tsmarkTalk;
}
