package com.gaea.service.agent;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.simulation.pojo.BusinessType;

/**
 * BusinessTypeService
 * <p>
 * @author LRR
 * @since 2025/12/16
 */
public interface BusinessTypeService {
    ResponseResult saveBusinessType(BusinessType businessType);

    ResponseResult deleteBusinessType(String businessTypeSig);

    ResponseResult getBusinessType(String typeTag);
}
