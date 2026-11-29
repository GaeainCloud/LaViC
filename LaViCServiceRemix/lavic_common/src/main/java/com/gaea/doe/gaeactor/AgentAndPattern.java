package com.gaea.doe.gaeactor;

import com.gaea.agentpattern.pojo.AgentRunningPattern;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

@Data
@AllArgsConstructor
@NoArgsConstructor
public class AgentAndPattern {
    private  AgentListDto agentList;
    private AgentRunningPattern agentRunningPattern;
}
