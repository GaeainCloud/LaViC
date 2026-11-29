package com.gaea.service.impl;

import cn.hutool.http.HttpUtil;
import cn.hutool.json.JSONUtil;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.TenantService;
import com.gaea.user.pojo.LoginUser;
import com.gaea.user.pojo.Tenant;
import com.gaea.util.CenterUtil;
import com.gaea.util.CommonData;
import com.gaea.util.GitLabUtil;
import com.mongodb.client.result.DeleteResult;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.io.IOException;
import java.util.List;

/**
 * @Description: 租户服务实现类
 * @Author: lrr
 * @Date: 2020/11/18 15:43
 */
@Service
public class TenantServiceImpl implements TenantService {

    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private CommonData commonData;
    @Autowired
    private GitLabUtil gitLabUtil;
    @Autowired
    private CenterUtil centerUtil;



    /**
     * 新增用户组（租户）：
     * 1、判断是否启用gitlab（后续可能会修改为使用javers）
     * 2、如果gitlab状态设置为启动，根据用户组信息创建gitlab中的用户组
     * 3、如果gitlab状态设置为关闭，则不创建gitlab中的用户组
     *
     * 4、判断中央服务器状态
     * 5、如果中央服务器状态设置为启动，则在中央服务器中添加用户组 （为了保证异地登录也可以登录）
     * 6、如果中央服务器状态设置为关闭，则不添加用户组
     *
     * 7、将用户组信息保存在本地
     *
     * 附： 本地的用户组信息需要与中央服务器以及gitlab中的用户组信息保持一致，其中gitlab只与租户id一直即可，一般不会有变动
     *     不联网换将下所有的数据以本地数据库中的为准
     *     联网环境下需要判断中央服务器是否开启，如果中央服务器开启，需要以中央服务器中的数据为准
     *     如果发现本地数据与中央服务器中的数据不一致，需要以中央服务器中的数据为准（暂定？？ ）
     *
     * @param tenant  用户组信息
     * @return 添加完之后的用户组信息
     */
    @Override
    public Tenant saveTenant(Tenant tenant) throws IOException {
        //创建gitLab用户组
        if(commonData.gitEnable) {
            String groupId = gitLabUtil.createGroup(tenant.getTenantId(), tenant.getTenantId());
            //获取租户gitLabToken
            String token = gitLabUtil.createGroupToken(groupId, tenant.getTenantId());
            tenant.setGitLabGroupId(groupId);
            tenant.setGitLabToken(token);
        }
        //获取中央服务器状态
        Boolean centralServerEnable = centerUtil.centralServerEnable;
        if (centralServerEnable) {
            //获取中央服务器路径
            String centralServerPath = centerUtil.centralServerUrl;
            String url = centralServerPath + "saveTenant";
            try {
                String tenantString = JSONUtil.toJsonStr(tenant);
                String response = HttpUtil.post(url,tenantString);
                System.out.println(response);
            } catch (Exception e) {
                throw new RuntimeException(e);
            }
        }
        return mongoTemplate.save(tenant);
    }


    /**
     * 修改用户组（租户）：
     * 1、判断中央服务器状态
     * 2、如果中央服务器状态设置为启动，则在中央服务器中修改用户组 （为了保证异地登录也可以登录）
     * 3、如果中央服务器状态设置为关闭，则不修改中央服务器中的用户组
     * 4、修改本地的用户组信息
     *
     * @param tenant 要修改的新的租户信息
     * @return 修改后的租户信息
     */
    @Override
    public Tenant updateTenant(Tenant tenant) {

        //获取中央服务器状态
        Boolean centralServerEnable = centerUtil.centralServerEnable;
        if (centralServerEnable) {
            //获取中央服务器路径
            String centralServerPath = centerUtil.centralServerUrl;
            String url = centralServerPath + "updateTenant";
            try {
                String tenantString = JSONUtil.toJsonStr(tenant);
                String response = HttpUtil.post(url,tenantString);
                System.out.println(response);
            } catch (Exception e) {
                throw new RuntimeException(e);
            }
        }

        return mongoTemplate.save(tenant);
    }


    /**
     * 删除用户组（租户）：
     * 为保证不影响其他的登录，此处删除只删除本地的用户组数据，不会删除中央服务器和gitlab中的数据。
     * @param tenantId 租户Id
     * @return 是否删除成功
     */
    @Override
    public Tenant updateStates(String tenantId,boolean states) {
        Tenant tenant = mongoTemplate.findById(tenantId, Tenant.class);
        tenant.setDelete(states);

        return mongoTemplate.save(tenant) ;
    }


    /**
     * 查询所有用户组(租户)
     * 使用租户Id/租户号进行模糊查询
     * @return 用户组(租户)列表
     */
    @Override
    public List<Tenant> findAllTenant(String tenantNum) {
        if (tenantNum != null) {
            Query query = new Query(Criteria.where("_id").regex(".*" + tenantNum + ".*"));
            List<Tenant> tenants = mongoTemplate.find(query, Tenant.class);
            return tenants;
        }else {
            return  mongoTemplate.findAll(Tenant.class);
        }
    }



    /**
     * 查询当前启用的租户
     * @return 当前启用的租户
     */
    @Override
    public Tenant getTenantByIsEnable() {
        Query query = new Query();
        query.addCriteria(Criteria.where("isEnable").is(true));
        return mongoTemplate.findOne(query, Tenant.class);
    }


    /**
     * 根据租户号(租户Id)查询租户
     * @param tenantId 租户号(租户Id)
     * @return 用户组（租户）信息
     */
    @Override
    public Tenant getTenantById(String tenantId) {
        return mongoTemplate.findById(tenantId, Tenant.class);
    }


    /**
     * 创建租户对应的gitlab用户组
     * @param tenantId 租户Id
     * @return 创建状态
     */
    @Override
    public String createGitGroup(String tenantId) throws IOException {
        Tenant tenant = mongoTemplate.findById(tenantId, Tenant.class);
        //创建gitLab用户组
        if(commonData.gitEnable) {
            String groupId = gitLabUtil.createGroup(tenant.getTenantName(), tenant.getTenantId());
            //获取租户gitLabToken
            String token = gitLabUtil.createGroupToken(groupId, tenant.getTenantId());
            tenant.setGitLabGroupId(groupId);
            tenant.setGitLabToken(token);
            mongoTemplate.save(tenant);
            return "创建成功";
        }else{
            return "gitlab未启用";
        }
    }


    /**
     * 根据租户Id列表查询租户信息
     * @param tenantIds  租户的id列表
     * @return 租户列表
     */
    @Override
    public List<Tenant> getTenantByIds(List<String> tenantIds) {
        // 构建查询对象
        Query query = new Query(Criteria.where("_id").in(tenantIds));
        return mongoTemplate.find(query, Tenant.class);
    }


    /**
     * 获取当前租户已被使用的DoE
     * @param tenantId
     * @return
     */
    @Override
    public int getUsedDoE(String tenantId) {
        // 构建查询对象
        Query query = new Query(Criteria.where("isDel").is(false));

        // 创建查询条件
        query.addCriteria(Criteria.where("tenantId").is(tenantId));

        List<LoginUser> user = mongoTemplate.find(query, LoginUser.class);
        int totalDoeMaxRunNum = user.stream()
                .mapToInt(LoginUser::getDoeMaxRunNum) // 将 DoeMaxRunNum 转换为 int 流
                .sum();

        return totalDoeMaxRunNum;
    }


}
