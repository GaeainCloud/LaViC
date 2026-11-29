package com.gaea.service.doe;


import com.gaea.doe.dto.DoeResultDto;
import com.gaea.doe.pojo.DoeResult;
import org.springframework.data.domain.Page;

import java.util.List;

/**
 * The interface Doe instance service.
 */
public interface DoeResultService {


    /**
     * Gets inst by config.
     *
     * @param pageNum  the page num
     * @param pageSize the page size
     * @param doeSig   the doe sig
     * @return the inst by config
     */
    Page<DoeResultDto> getDoeResultByConfig(String pageNum, String pageSize, String doeSig);

    /**
     * Save doe inst doe instance.
     *
     * @param doeResult the doe instance
     * @return the doe instance
     */
    DoeResult saveDoeResult(DoeResult doeResult);

    /**
     * 清空某一配置下的所有运行*
     *
     * @param doeSig the doe sig
     */
    void deleteDoeResultByConfig(String doeSig);


    /**
     * 获取某一配置下的所有运行实例
     *
     * @param doeSig the doe sig
     * @return all inst by config
     */
    List<DoeResult> getAllDoeResultByConfig(String doeSig);

    /**
     * 根据运行id查询运行信息
     *
     * @param doeInstSig the doe inst sig
     * @return instance by id
     */
    DoeResult getDoeResultById(String doeInstSig);


    /**
     * 批量删除运行
     *
     * @param doeInstSiglist the doe inst siglist
     */
    void deleteBatch(List<String> doeInstSiglist);

    /**
     * 根据某个字段排序查询所有DOE
     * @param configId
     * @param optimizationMethod
     * @return
     */
    List<DoeResult> getAllDoeResultByOm(String configId, int optimizationMethod);

    /**
     * 获取单体启动的DoE下的运行
     * @param doeConfigSig
     * @return
     */
    DoeResult getSingletonDoeResult(String doeConfigSig);

    List<DoeResult> getDoeResultByUserId(String userId);
}
