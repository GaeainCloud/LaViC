package com.gaea.agentinst.dto;

import com.gaea.agent.pojo.Action;
import lombok.Data;

import java.util.List;

/**
 * The type Pattern action.
 *
 * @Author lrr
 * @Date 2024 /2/6 15:58
 */
@Data
public class PatternAction {
    /**
     * 运行样式id
     */
    private String patternId;

    /**
     * 动作集合
     */
    private List<Action> action;
}
