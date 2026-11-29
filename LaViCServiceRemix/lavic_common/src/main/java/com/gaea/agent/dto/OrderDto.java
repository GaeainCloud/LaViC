package com.gaea.agent.dto;

import com.gaea.agent.pojo.Action;
import com.gaea.agent.pojo.OODA;
import com.gaea.agent.pojo.Variable;
import lombok.Data;

import java.util.List;

/**
 * OrderDto
 * <p>
 * @author LRR
 * @since 2025/7/15
 */
@Data
public class OrderDto {
    private String agentKey;
    private  List<Variable> vardefs;
    private  List<Action> axns;
    private  List<OODA> oodas;

}
