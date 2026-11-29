package com.gaea.service.doe;

import com.gaea.doe.pojo.ContainerPort;
import com.gaea.doe.pojo.DoeInstanceConnect;
import io.kubernetes.client.openapi.models.V1ContainerPort;

import java.util.List;
import java.util.Map;

/**
 * The interface Port service.
 */
public interface PortService {

    /**
     * 获取回收的端口
     *
     * @return false port
     */
    List<Integer> getFalsePort();

    /**
     * 获取已使用的端口
     *
     * @return true port
     */
    List<Integer> getTruePort();


    /**
     * Gets max port.
     *
     * @return the max port
     */
    int getMaxPort();

    /**
     * Sets port true.
     *
     * @param port the port
     */
    void setPortTrue(int port);

    /**
     * Save port.
     *
     * @param port the port
     */
    void savePort(int port);

    /**
     * Sets port false.
     *
     * @param connects the port
     */
    void setPortFalse(List<DoeInstanceConnect> connects);

    /**
     * Sets max port.
     *
     * @param maxPort the max port
     */
    void setMaxPort(int maxPort);

    /**
     * Update batch.
     *
     * @param allPort the all port
     */
    void updateBatch(List<Integer> allPort);

    /**
     * Delete port.
     *
     * @param allPort the all port
     */
    void deletePort(List<Integer> allPort);

    void getGaeactorPort(List<ContainerPort> connectPorts, Map<String, Integer> portMap);
}
