package com.gaea.agent.pojo;

import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import org.springframework.data.annotation.Id;

/**
 * AgentCommonlyUsed
 * <p>
 * @author LRR
 * @since 2025/6/19
 */
@Data
public class AgentCommonlyUsed {
    /**
     * agent键
     * agentkey_12345abcde
     */
    @Id
    @ApiModelProperty("Agent唯一标识")
    private String agentKey = "AGENTKEY_" + SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * agent名称
     */
    @ApiModelProperty("agent名称")
    private String agentName = "";


    /**
     * Agent描述
     */
    @ApiModelProperty("Agent描述")
    private String agentDesc;

    /**
     * 缩略图
     */
    @ApiModelProperty("缩略图")
    private String agentThumbnail;

    /**
     * Agent类型
     */
    @ApiModelProperty("Agent类型")
    private String agentType = "";

}
