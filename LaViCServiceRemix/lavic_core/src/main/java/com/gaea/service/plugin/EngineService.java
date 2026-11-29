package com.gaea.service.plugin;


import com.gaea.plugin.pojo.csplugin.Engine;
import com.gaea.plugin.pojo.csplugin.ParamSeq;
import com.gaea.plugin.pojo.csplugin.Protocol;
import org.springframework.data.domain.Page;

import java.util.List;

/**
 * The interface Engine service.
 */
public interface EngineService {
    /**
     * Save engine engine.
     *
     * @param engine the engine
     * @return the engine
     */
    Engine saveEngine(Engine engine);

    /**
     * Gets all engine.
     *
     * @param pageNum  the page num
     * @param pageSize the page size
     * @return the all engine
     */
    Page<Engine> getAllEngine(Integer pageNum, Integer pageSize);

    /**
     * Gets engine by key.
     *
     * @param keyedName the keyed name
     * @return the engine by key
     */
    Engine getEngineByKey(String keyedName);

    /**
     * Gets engine param by key.
     *
     * @param keyedName the keyed name
     * @param msgKey    the msg key
     * @return the engine param by key
     */
    List<ParamSeq> getEngineParamByKey(String keyedName, String msgKey);

    /**
     * Gets protocol by key.
     *
     * @param keyedName the keyed name
     * @return the protocol by key
     */
    Protocol getProtocolByKey(String keyedName);
}
