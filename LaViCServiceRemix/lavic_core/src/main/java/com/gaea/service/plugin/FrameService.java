package com.gaea.service.plugin;

import com.gaea.plugin.pojo.csplugin.Byte;
import com.gaea.plugin.pojo.csplugin.Enum;
import com.gaea.plugin.pojo.csplugin.FrameDefinition;
import org.springframework.data.domain.Page;

/**
 * The interface Frame service.
 */
public interface FrameService {
    /**
     * Save frame frame definition.
     *
     * @param frame the frame
     * @return the frame definition
     */
    FrameDefinition saveFrame(FrameDefinition frame);

    /**
     * Gets enum by name.
     *
     * @param enumName the enum name
     * @return the enum by name
     */
    Enum getEnumByName(String enumName);

    /**
     * Update bytes by enum name and bytes boolean.
     *
     * @param enumName the enum name
     * @param by       the by
     * @return the boolean
     */
    Boolean updateBytesByEnumNameAndBytes(String enumName, Byte by);

    /**
     * Update bytes by enum by name boolean.
     *
     * @param en the en
     * @return the boolean
     */
    Boolean updateBytesByEnumByName(Enum en);


    /**
     * Gets all frame.
     *
     * @param pageNum  the page num
     * @param pageSize the page size
     * @return the all frame
     */
    Page<FrameDefinition> getAllFrame(Integer pageNum, Integer pageSize);

    /**
     * Gets frame by key.
     *
     * @param keyedName the keyed name
     * @return the frame by key
     */
    FrameDefinition getFrameByKey(String keyedName);
}
