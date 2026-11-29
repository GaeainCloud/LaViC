package com.gaea.agentpattern.pojo;


import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;

/**
 * The type Agent running pattern.
 *
 * @Author lrr
 * @Date 2023 /9/7 15:14
 */
@Data
@Document(collection = "AgentRunningPattern") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("Agent运行样式")
public class  AgentRunningPattern {

    /**
     * 运行样式指纹
     */
    @Id
    @ApiModelProperty("运行样式指纹")
    private String patternSig = "pttn_"+ SnowflakeIdGenerator.getInstance().nextId().toString();


    /**
     * 运行样式名称
     */
    @ApiModelProperty("运行样式名称")
    private String patternName;


    /**
     * 运行样式英文名称
     */
    @ApiModelProperty("运行样式英文名称")
    private String patternNameI18n;


    /**
     * 运行样式描述
     */
    @ApiModelProperty("运行样式描述")
    private String patternNote;


    /**
     * 参与运行样式的agent列表
     */
    @ApiModelProperty("参与运行样式的agent列表")
    private List<PatternAgent> patternAgents;


    /**
     * 时间线对象
     */
    @ApiModelProperty("时间线对象")
    private  List<Timeline> timelines;

    /**
     * 建改人员建改时间
     */
    @ApiModelProperty("建改人员建改时间")
    private Audit audit;
}
