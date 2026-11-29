package com.gaea.service;



import com.gaea.cmo.util.ResponseResult;
import com.gaea.user.pojo.Tenant;

import java.io.IOException;
import java.util.List;

/**
 * @Description: 租户服务接口
 * @Author: lrr
 * @Date: 2022/12/19 15:43
 */
public interface TenantService {

    Tenant saveTenant(Tenant tenant) throws IOException;

    Tenant updateTenant(Tenant tenant);

    Tenant updateStates(String id,boolean states);

    List<Tenant> findAllTenant(String tenantNum);

    Tenant getTenantByIsEnable();

    Tenant getTenantById(String tenantId);

    String createGitGroup(String tenantId) throws IOException;

    List<Tenant> getTenantByIds(List<String> tenantIds);

    int getUsedDoE(String tenantId);

}
