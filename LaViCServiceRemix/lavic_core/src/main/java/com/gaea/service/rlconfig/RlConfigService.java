package com.gaea.service.rlconfig;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.rlconfig.pojo.RlConfig;

/**
 * RlConfigService
 * <p>
 * @author LRR
 * @since 2026/1/20
 */
public interface RlConfigService {

    ResponseResult getAllRlConfig(String userId, String configName, String order,  String modelUrl, Integer status, String pageNum, String pageSize);

    ResponseResult getRlConfigCount(String userId);

    ResponseResult getRlConfigById(String configSig);

    ResponseResult saveRlConfig(RlConfig rlConfig,String userId);

    ResponseResult updateRlConfig(RlConfig rlConfig, String userId);

    ResponseResult deleteRlConfig(String configSig);

    ResponseResult runRlConfig(String token,String configSig);

    ResponseResult stopRlConfig(String configSig);
}
