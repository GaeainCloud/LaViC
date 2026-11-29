package com.gaea.doe.gaeactor;

import lombok.Data;

import java.util.List;

/**
 * SensingAgent
 * <p>
 * @author LRR
 * @since 2025/12/31
 */
@Data
public class SensingAgent {
    private List<String> agentsId;
    private List<String> agentLabels;
    private String recordSig;
}
