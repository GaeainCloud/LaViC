package com.gaea.doe.neo4j;

import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

/**
 * The type Neo 4 j relation ship.
 */
@Data
@AllArgsConstructor
@NoArgsConstructor
public class Neo4jRelationShip {

    /**
     * 关系id
     */
    private Long identity;

    /**
     * 开始节点Id
     */
    private Long start;

    /**
     * 结束节点Id
     */
    private Long end;

    /**
     * 关系属性
     */
    private NeoRelationshipProperty properties;

    /**
     * 关系类型
     */
    private String type;
}
