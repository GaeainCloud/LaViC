package com.gaea.doe.gaeactor;

import lombok.Data;

import java.util.ArrayList;
import java.util.List;

/**
 * The type Agent pattern dto.
 *
 * @Author lrr
 * @Date 2023 /10/7 12:58
 */
@Data
public class AgentPatternDto {
    /**
     * The Agent runtime ids.
     */
    List<String> agentRuntimeIds= new ArrayList<String>();
}
