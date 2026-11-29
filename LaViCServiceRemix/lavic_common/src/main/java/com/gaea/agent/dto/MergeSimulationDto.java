package com.gaea.agent.dto;

import lombok.Data;

import java.util.List;

/**
 * The type Merge simulation dto.
 */
@Data
public class MergeSimulationDto {
    /**
     * 合并/拆分后的想定名称
     */
    private String simulationName;

    /**
     * 需要合并/拆分的想定ID
     */
    private List<String> simulationIdList;

    /**
     * 新想定运行样式ID列表
     */
    private List<String> patternSigList;
}
