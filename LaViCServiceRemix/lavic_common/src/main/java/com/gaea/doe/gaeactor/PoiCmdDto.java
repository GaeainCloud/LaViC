package com.gaea.doe.gaeactor;

import lombok.Data;

import java.util.List;

/**
 * PoiCmdDto
 * <p>
 * @author LRR
 * @since 2026/1/4
 */
@Data
public class PoiCmdDto {
    private String recordSig;

    private String poiname;

    private String poicmd;

    private String patternId;

    private String agentId;

    private List<PoiCmdParameter> parameters;
}

@Data
class PoiCmdParameter{
    private String axnKeyword;
    private List<String> axnVars;
}
