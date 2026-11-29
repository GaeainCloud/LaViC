package com.gaea.doe.dto;

import com.gaea.doe.gaeactor.DoEConfigDto;
import com.gaea.doe.gaeactor.DoctrinesDto;
import com.gaea.doe.gaeactor.Formations;
import com.gaea.doe.pojo.DoEConfig;
import com.gaea.doe.pojo.DoeInstanceConnect;
import com.gaea.doe.pojo.DoeResult;
import com.gaea.doe.pojo.SimulationRecord;
import com.gaea.simulation.pojo.RunningPattern;
import com.gaea.simulation.pojo.Simulation;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.List;

/**
 * QueueObject
 * <p>
 *
 * @author LRR
 * @since 2025/5/8
 */
@Data
@NoArgsConstructor
@AllArgsConstructor
public class QueueObject {
    private String recordSig;
    private DoeResult doeResult;
    private Simulation simulation;
    private DoEConfig doe;
    private SimulationRecord simulationRecord;
    private DoeInstanceConnect connect;
}
