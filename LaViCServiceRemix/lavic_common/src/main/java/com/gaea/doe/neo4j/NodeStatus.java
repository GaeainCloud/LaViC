package com.gaea.doe.neo4j;

import com.fasterxml.jackson.annotation.JsonProperty;
import lombok.Data;

/**
 * The type Node status.
 */
@Data
public class NodeStatus {

    /**
     * 生命值
     */
    @JsonProperty("hp")
    private Double HealthPoints;
}
