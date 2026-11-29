package com.gaea.service.plugin;

import com.gaea.plugin.pojo.SmdComponent;
import org.springframework.data.domain.Page;

/**
 * SmdComponentService
 * <p>
 *
 * @Description: TODO
 * @author：LRR
 * @date：2025/2/6
 */
public interface SmdComponentService {
    SmdComponent saveSmdComponent(SmdComponent smdComponent, String userId);

    SmdComponent updateSmdComponent(SmdComponent smdComponent, String userId);

    Page<SmdComponent> getAllSmdComponent(String pageNum, String pageSize,String smdComponentName,String createdBy);

    SmdComponent getSmdComponentByAgentKey(String agentKey);

    boolean deleteSmdComponentByAgentKey(String agentKey);
}
