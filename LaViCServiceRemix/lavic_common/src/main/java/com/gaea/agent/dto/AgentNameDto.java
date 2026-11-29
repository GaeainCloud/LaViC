package com.gaea.agent.dto;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

/**
 * AgentNameDto
 * <p>
 * @author LRR
 * @since 2025/6/18
 */
@Data
@Document(collection = "Agent") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("仿真模型")
@JsonIgnoreProperties(ignoreUnknown = true)
public class AgentNameDto {
    /**
     * agent键
     * agentkey_12345abcde
     */
    @Id
    @ApiModelProperty("Agent唯一标识")
    private String agentKey ;



    /**
     * agent名称
     */
    @ApiModelProperty("agent名称")
    private String agentName = "";
}
