package com.gaea.service;


import com.gaea.check.pojo.LavicService;
import org.springframework.web.servlet.mvc.method.annotation.SseEmitter;

import java.util.List;

/**
 * The interface Check service.
 */
public interface CheckService {
    /**
     * Gets all service.
     *
     * @param userId the user id
     * @return the all service
     */
    void startMonitor(String userId,SseEmitter emitter);


    void stopMonitor();

    /**
     * Restart service.
     *
     * @param serviceName the service name
     */
    void restartService(String serviceName);

    /**
     * Gets service log.
     *
     * @param serviceName the service name
     * @return the service log
     */
    List<String> getServiceLog(String serviceName);
}
