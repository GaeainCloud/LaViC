package com.gaea.agent.pojo;


import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

/**
 * The type Agent commit.
 */
@Data
@Document(collection = "AgentCommit") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("Agent以及Agent对应的Commit")
public class AgentCommit {

    /**
     * * id
     */
     @ApiModelProperty("id")
     @Id
     private String id;


    /**
     * agentKey
     */
    @ApiModelProperty("agentKey")
    private String agentKey;

    /**
     *  agent提交的hash
     */
    @ApiModelProperty("agent提交的hash")
    private String commitHash;
}
