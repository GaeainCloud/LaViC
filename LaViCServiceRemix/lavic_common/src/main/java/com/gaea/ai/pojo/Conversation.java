package com.gaea.ai.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import com.gaea.cmo.util.TimeUtil;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

/**
 * Conversation
 * <p>
 *
 * @author LRR
 * @since 2025/2/28
 */
@Data
@Document(collection = "Conversation") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("会话")
@JsonIgnoreProperties(ignoreUnknown = true)
@NoArgsConstructor
@AllArgsConstructor
public class Conversation {

    /**
     * 会话Id
     */
    @Id
    @ApiModelProperty("会话Id")
    private String conversationId ="cvs_" +  SnowflakeIdGenerator.getInstance().nextId();

    /**
     * 机器人Id
     */
    @ApiModelProperty("机器人Id")
    private String botId;


    /**
     * 想定Id
     */
    @ApiModelProperty("想定Id")
    private String simulationId;


    /**
     * 会话名称
     */
    @ApiModelProperty("会话名称")
    private String name = "新对话";

    /**
     * 创建时间
     */
    @ApiModelProperty("创建时间")
    private String createOn = TimeUtil.getCurrentTime();

    /**
     * 创建人
     */
    @ApiModelProperty("创建人")
    private String createBy;



    /**
     * 状态
     */
    @ApiModelProperty("状态")
    private boolean status = true;

}
