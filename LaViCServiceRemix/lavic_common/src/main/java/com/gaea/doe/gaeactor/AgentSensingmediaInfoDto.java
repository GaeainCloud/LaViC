package com.gaea.doe.gaeactor;

import lombok.Data;

/**
 * AgentSensingmediaInfoDto
 * <p>
 * @author LRR
 * @since 2026/1/4
 */
@Data
public class AgentSensingmediaInfoDto {

    private String agentId;
    private String sensingmediaId;
    private int requestRes;
    private int requestCode;
    private String recordSig;

}
