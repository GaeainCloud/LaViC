package com.gaea.doe.gaeactor;

import com.fasterxml.jackson.annotation.JsonProperty;
import lombok.Data;

/**
 * The type Agent runtime.
 */
@Data
public class AgentRuntime {
    @JsonProperty("agentRuntimeId")
    private String agentRuntimeId;

    @JsonProperty("agentsId")
    private String[] agentsId;

    @JsonProperty("operateStatus")
    private String operateStatus;

    @JsonProperty("operateError")
    private String operateError;


    // 省略构造函数和getter/setter方法
}
