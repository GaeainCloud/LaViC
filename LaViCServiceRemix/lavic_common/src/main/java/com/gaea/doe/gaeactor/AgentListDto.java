package com.gaea.doe.gaeactor;


import com.gaea.agent.pojo.Agent;
import lombok.Data;

import java.util.HashSet;
import java.util.Set;

/**
 * 、发送给gaeactor的数据
 *
 * @Author lrr
 * @Date 2023 /9/25 18:57 代理列表。传给GaeaActor数据用*
 */
@Data
public class AgentListDto {
    private Set<Agent> agents=new HashSet<>();
}
