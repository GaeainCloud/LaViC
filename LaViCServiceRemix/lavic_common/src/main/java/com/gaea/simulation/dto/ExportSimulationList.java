package com.gaea.simulation.dto;

import lombok.Data;

import javax.xml.bind.annotation.XmlElement;
import javax.xml.bind.annotation.XmlRootElement;
import java.util.List;

/**
 * The type Export simulation list.
 */
@XmlRootElement(name = "simulationList")
@Data
public class ExportSimulationList {
    private List<ExportSimulation> simulations;

    /**
     * Gets simulations.
     *
     * @return the simulations
     */
    @XmlElement(name = "simulation") // 假设XML中的每个条目是<Simulation>
    public List<ExportSimulation> getSimulations() {
        return simulations;
    }
}
