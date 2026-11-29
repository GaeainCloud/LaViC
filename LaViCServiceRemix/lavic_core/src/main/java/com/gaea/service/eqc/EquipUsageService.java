package com.gaea.service.eqc;


import com.gaea.eqc.pojo.EquipUsage;
import org.springframework.data.domain.Page;

/**
 * The interface Equip usage service.
 */
public interface EquipUsageService {
    /**
     * Save equip usage equip usage.
     *
     * @param equipUsage the equip usage
     * @return the equip usage
     */
    EquipUsage saveEquipUsage(EquipUsage equipUsage);

    /**
     * Gets all equip usage.
     *
     * @param pageNum  the page num
     * @param pageSize the page size
     * @return the all equip usage
     */
    Page<EquipUsage> getAllEquipUsage(String pageNum, String pageSize);

    /**
     * Gets equip usage by id.
     *
     * @param id the id
     * @return the equip usage by id
     */
    EquipUsage getEquipUsageById(String id);

    /**
     * Delete equip usage boolean.
     *
     * @param ispSig the isp sig
     * @return the boolean
     */
    boolean deleteEquipUsage(String ispSig);
}
