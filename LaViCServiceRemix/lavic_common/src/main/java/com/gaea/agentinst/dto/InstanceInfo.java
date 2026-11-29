package com.gaea.agentinst.dto;

import lombok.Data;

import java.util.List;

/**
 * The type Instance info.
 */
@Data
public class InstanceInfo {
    /**
     * 实例id列表
     */
    private List<String> agentIds;

    /**
     * 实例参与方警告信息
     */
    private List<String> instWarnings;
}
