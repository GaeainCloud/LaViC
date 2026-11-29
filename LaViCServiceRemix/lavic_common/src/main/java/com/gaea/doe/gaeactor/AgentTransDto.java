package com.gaea.doe.gaeactor;

import lombok.Data;

/**
 * AgentTransDto
 * <p>
 * @author LRR
 * @since 2026/1/4
 */
@Data
public class AgentTransDto {
    private String recordSig;

    private String agentId;

    private String sensingmediamodsig;
    private boolean transswitch;

    private boolean bset;

    private String selecttargetid;
}
