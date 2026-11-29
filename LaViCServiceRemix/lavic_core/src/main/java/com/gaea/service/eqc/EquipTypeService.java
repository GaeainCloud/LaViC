package com.gaea.service.eqc;

import com.gaea.eqc.EquipInfo;
import com.gaea.eqc.pojo.EquipType;
import org.springframework.data.domain.Page;

/**
 * The interface Equip type service.
 */
public interface EquipTypeService {
    /**
     * Save equip type equip type.
     *
     * @param equipType the equip type
     * @return the equip type
     */
    EquipType saveEquipType(EquipType equipType);

    /**
     * Gets all equip type.
     *
     * @param pageNum  the page num
     * @param pageSize the page size
     * @return the all equip type
     */
    Page<EquipType> getAllEquipType(String pageNum, String pageSize);

    /**
     * Gets equip type by id.
     *
     * @param id the id
     * @return the equip type by id
     */
    EquipType getEquipTypeById(String id);

    /**
     * Delete equip type boolean.
     *
     * @param ispSig the isp sig
     * @return the boolean
     */
    boolean deleteEquipType(String ispSig);

    /**
     * Publish equip type equip info.
     *
     * @param userId  the user id
     * @param isMerge the is merge
     * @return the equip info
     */
    EquipInfo publishEquipType(String userId, boolean isMerge);

    /**
     * Subscribe equip type equip info.
     *
     * @param userId the user id
     * @return the equip info
     */
    EquipInfo subscribeEquipType(String userId);
}
