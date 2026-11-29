package com.gaea.doe.gaeactor;

import lombok.Data;

import java.util.List;

/**
 * The type Agent pattern status.
 *
 * @Author lrr
 * @Date 2023 /10/7 13:15
 */
@Data
public class AgentPatternStatus {

    /**
     * 运行样式状态数据
     */
    private List<AgentRuntime> agentRuntime;

    /**
     * websocket路径
     */
    private String socketUrl;

}
