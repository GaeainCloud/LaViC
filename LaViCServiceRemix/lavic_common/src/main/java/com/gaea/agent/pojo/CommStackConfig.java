package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.ArrayList;
import java.util.List;

/**
 * CommStackConfig
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("仿真模型的通信协议配置")
@JsonIgnoreProperties(ignoreUnknown = true)
public class CommStackConfig {

    /**
     * 报文引擎总结
     * 根据后续协议栈中引擎状态做汇总，在系统最开始初始化时，就进行协议引擎的实例化
     */
    @ApiModelProperty("报文引擎总结")
    private List<String> refFrameEnginesSummary = new ArrayList<String>();

    /**
     * 协议栈列表
     */
    @ApiModelProperty("协议栈列表")
    private List<CommStack> commStacks = new ArrayList<CommStack>();

}

