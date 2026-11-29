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

import java.util.List;

/**
 * Message
 * <p>
 *
 * @author LRR
 * @since 2025/2/28
 */
@Data
@Document(collection = "Message") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("与机器人聊天消息")
@JsonIgnoreProperties(ignoreUnknown = true)
@NoArgsConstructor
@AllArgsConstructor
public class Message {

    /**
     * 消息Id
     */
    @Id
    @ApiModelProperty("消息Id")
    private String msgId = "msg_" + SnowflakeIdGenerator.getInstance().nextId();

    /**
     * 会话Id
     */
    @ApiModelProperty("会话Id")
    private String conversationId;

    /**
     * 机器人Id
     */
    @ApiModelProperty("机器人Id")
    private String botId;

    /**
     * 角色
     */
    @ApiModelProperty("角色")
    private String role;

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
     * 深度思考
     */
    @ApiModelProperty("深度思考")
    private List<Object> think;


    /**
     * 消息内容
     */
    @ApiModelProperty("内容")
    private String content;


    /**
     * 源文件
     */
    @ApiModelProperty("源文件")
    private List<SourceFile> sourceFiles;


    /**
     * 时间戳
     */
    @ApiModelProperty("时间戳")
    private Long timestamp = System.currentTimeMillis();

}
