package com.gaea.simulation.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * The type Specific agent instance.
 */
@Data
public class SpecificAgentInstance {
    /**
     * 想定下的实例Id
     */
    @ApiModelProperty("想定下的实例Id")
    private String agentId;

    /**
     * 代理身份描述
     */
    @ApiModelProperty("Agent身份描述")
    private String deputyDescriptor;
}
