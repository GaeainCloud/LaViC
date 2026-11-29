package com.gaea.agentinst.pojo;

import lombok.Data;

/**
 * NeoRelation
 * 实例的关系图
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
public class NeoRelation {
    private String startNodeId;
    // 关系类型
    private String type;
    private String endNodeId;
}
