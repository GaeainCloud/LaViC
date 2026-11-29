package com.gaea.check.pojo;

import com.gaea.agent.pojo.Agent;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.List;

/**
 * The type Check agent.
 */
@Data
@AllArgsConstructor
@NoArgsConstructor
public class CheckAgent {
    private List<Agent> agents;
}
