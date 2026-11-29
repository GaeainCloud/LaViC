package com.gaea.doe.neo4j;


import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

/**
 * The type Neo 4 j node.
 */
@Data
@AllArgsConstructor
@NoArgsConstructor
public class Neo4jNode {

    /**
     * 节点编号
     */
    private Long identity;

    /**
     * 属性信息
     */
    private NeoNodeProperty properties;

}
