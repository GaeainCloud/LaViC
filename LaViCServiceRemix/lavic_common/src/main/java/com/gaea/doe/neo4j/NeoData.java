package com.gaea.doe.neo4j;

import lombok.Data;

import java.util.List;

/**
 * The type Neo data.
 */
@Data
public class NeoData {

    /**
     * * 起始点信息
     */
    private List<NeoNodeProperty> nodes;

    /**
     * * 关系
     */
    private NeoRelationshipProperty relation;

    /**
     * 想定记录ID
     */
    private String recordSig;



}
