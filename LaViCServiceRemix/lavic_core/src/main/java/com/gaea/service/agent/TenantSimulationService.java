package com.gaea.service.agent;


import com.gaea.user.pojo.TenantSimulation;

import java.util.List;

/**
 * The interface Tenant simulation service.
 */
public interface TenantSimulationService {
    /**
     * Save tenant simulation tenant simulation.
     *
     * @param tenantSimulation the tenant simulation
     * @return the tenant simulation
     */
    TenantSimulation saveTenantSimulation(TenantSimulation tenantSimulation);

    /**
     * Gets relation by tenant.
     *
     * @param tenantIds the tenant ids
     * @return the relation by tenant
     */
    List<TenantSimulation> getRelationByTenant(List<String> tenantIds);

    /**
     * Gets relation by tenant and sim.
     *
     * @param sim the sim
     * @return the relation by tenant and sim
     */
    TenantSimulation getRelationByTenantAndSim(TenantSimulation sim);
}
