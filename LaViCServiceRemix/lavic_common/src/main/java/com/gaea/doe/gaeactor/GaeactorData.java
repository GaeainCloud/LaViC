package com.gaea.doe.gaeactor;


import lombok.Data;

import java.util.List;

/**
 * The type Gaeactor data.
 */
@Data
public class GaeactorData {

    private List<AgentAndPattern> agentAndPatterns;

    private DoctrinesDto doctrinesDto;

    private Formations formations;

    private List<GaeactorBuild> builds;

    private List<GaeactorWeather> weatherModels;

    private DoEConfigDto doeConfig;
}
