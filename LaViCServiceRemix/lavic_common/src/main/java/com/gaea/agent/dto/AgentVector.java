package com.gaea.agent.dto;

import com.gaea.user.pojo.TenantAgent;
import lombok.AllArgsConstructor;
import lombok.Data;

import java.util.List;

/**
 * AgentVector
 * <p>
 * @author LRR
 * @since 2025/7/9
 */
@Data
@AllArgsConstructor
public class AgentVector {
    private List<TenantAgent> agents;
    private String authToken;
}
