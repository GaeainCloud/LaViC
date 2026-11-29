package com.gaea.service.eqc;


import com.gaea.eqc.pojo.InstallPosition;
import org.springframework.data.domain.Page;

/**
 * The interface Install position service.
 */
public interface InstallPositionService {
    /**
     * *添加安装位置
     *
     * @param installPosition the install position
     * @return install position
     */
    InstallPosition saveInstallPosition(InstallPosition installPosition);

    /**
     * Gets all install position.
     *
     * @param pageNum  the page num
     * @param pageSize the page size
     * @return the all install position
     */
    Page<InstallPosition> getAllInstallPosition(String pageNum, String pageSize);

    /**
     * Gets install position by id.
     *
     * @param id the id
     * @return the install position by id
     */
    InstallPosition getInstallPositionById(String id);

    /**
     * Delete install position boolean.
     *
     * @param ispSig the isp sig
     * @return the boolean
     */
    boolean deleteInstallPosition(String ispSig);
}

