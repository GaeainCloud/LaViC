package com.gaea.service.doe;

import java.util.List;

/**
 * DebugService
 * <p>
 *
 * @author LRR
 * @since 2025/3/7
 */
public interface DebugService {
    List<Object> getDebugData(String simulationSig,String doeInstSig, String dbName);
}
