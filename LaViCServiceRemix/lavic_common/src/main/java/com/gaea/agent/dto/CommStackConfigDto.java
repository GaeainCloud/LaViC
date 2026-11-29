package com.gaea.agent.dto;

import com.gaea.agent.pojo.CommStack;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Comm stack config dto.
 */
@Data
public class CommStackConfigDto {

    /**
     * 智能体agentkey
     */
    @ApiModelProperty("agentKey")
    private String agentKey;
    /**
     * 报文引擎总结
     * 根据后续协议栈中引擎状态做汇总，在系统最开始初始化时，就进行协议引擎的实例化
     */
    @ApiModelProperty("报文引擎总结")
    private List<String> refFrameEnginesSummary;

    /**
     * 协议栈列表
     */
    @ApiModelProperty("协议栈列表")
    private List<CommStack> commStacks;
}
