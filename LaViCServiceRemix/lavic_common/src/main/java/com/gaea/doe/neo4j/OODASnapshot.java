package com.gaea.doe.neo4j;

import com.fasterxml.jackson.annotation.JsonProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.io.Serializable;
import java.util.Set;

/**
 * The type Ooda snapshot.
 */
@Data
@AllArgsConstructor
@NoArgsConstructor
public class OODASnapshot implements Serializable {
    @JsonProperty("nodes")
    private Set<Neo4jNode> nodes;

    @JsonProperty("relationShips")
    private Set<Neo4jRelationShip> relationShips;

    @JsonProperty("simTime")
    private Double simTime;

    /**
     * Instantiates a new Ooda snapshot.
     *
     * @param nodes the nodes
     */
    public OODASnapshot(Set<Neo4jNode> nodes) {
        this.nodes = nodes;
    }
}
