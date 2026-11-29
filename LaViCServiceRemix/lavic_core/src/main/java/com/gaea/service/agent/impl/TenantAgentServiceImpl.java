package com.gaea.service.agent.impl;

import cn.hutool.http.HttpUtil;
import cn.hutool.json.JSONArray;
import cn.hutool.json.JSONObject;
import cn.hutool.json.JSONUtil;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.agent.TenantAgentService;
import com.gaea.user.pojo.LoginUser;
import com.gaea.user.pojo.TenantAgent;
import com.gaea.util.CenterUtil;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.*;
import java.util.stream.Collectors;

/**
 * The type Tenant agent service.
 */
@Service
public class TenantAgentServiceImpl implements TenantAgentService {
    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private CenterUtil centerUtil;


    @Override
    public TenantAgent saveTenantAgent(TenantAgent tenantAgent, boolean gitEnable) {
        Boolean centralServerEnable = centerUtil.centralServerEnable;

        if (centralServerEnable && gitEnable) {
            System.out.println("添加数据到中央服务器");
            //添加用户与租户的关系到中央服务器
            String url = centerUtil.centralServerUrl + "saveTenantAgent";
            System.out.println(url);
            String tenantAgentString = JSONUtil.toJsonStr(tenantAgent);
            HttpUtil.post(url, tenantAgentString);
        }
        return mongoTemplate.save(tenantAgent);
    }



    @Override
    public List<TenantAgent> getTenantAgentByTenantId(List<String> tenantIds) {
        Boolean centralServerEnable = centerUtil.centralServerEnable;

        List<TenantAgent> tenantAgents = new ArrayList<>();

        Query query = new Query(Criteria.where("tenantId").in(tenantIds));
        List<TenantAgent> tenantAgentList = mongoTemplate.find(query, TenantAgent.class);
        tenantAgents.addAll(tenantAgentList);
        HashSet<TenantAgent> tenantAgents1 = new HashSet<>(tenantAgents);

        return new ArrayList<>(tenantAgents1);
    }


    /**
     * 获取远程的Agent
     *
     * @param agentName
     * @param userId
     * @return
     */
    @Override
    public List<TenantAgent> getRemoteAllAgent(String agentName, String userId) {
        List<TenantAgent> tenantAgents = new ArrayList<>();
        //获取用户信息
        LoginUser loginUser = mongoTemplate.findById(userId, LoginUser.class);
        //获取租户
        List<String> tenantIds = loginUser.getTenantId();

        //中央服务器信息
        Boolean centralServerEnable = centerUtil.centralServerEnable;
        //如果中央服务器可用，首先从中央服务器获取数据。如果中央服务器不可用，从本地获取数据
        if (centralServerEnable) {
            //查询用户与租户的关系到中央服务器
            String url = centerUtil.centralServerUrl + "findAgentByTenantId";
            Map<String, Object> map = new HashMap<>();
            map.put("tenantIds", tenantIds);
            map.put("agentName", agentName);

            try {
                String response = HttpUtil.get(url, map);
                JSONObject jsonObject = JSONUtil.parseObj(response);
                JSONArray data = jsonObject.getJSONArray("data");
                for (int i = 0; i < data.size(); i++) {
                    JSONObject object = data.getJSONObject(i);
                    TenantAgent tenantAgent = JSONUtil.toBean(object.toString(), TenantAgent.class);
                    tenantAgents.add(tenantAgent);
                }
            } catch (Exception e) {
                throw new RuntimeException(e);
            }

        }
        return tenantAgents;
    }

    /**
     * 根据agentKey查询租户
     * @return
     */
    @Override
    public  List<TenantAgent> getTenantAgentByAgentKey(String agentKey) {
        Query query = new Query(Criteria.where("agentKey").is(agentKey));
        return mongoTemplate.find(query, TenantAgent.class);
    }


    /**
     *
     * @return
     */
    @Override
    public Map<String, List<TenantAgent>> getAllTenantAgent() {
        List<TenantAgent> tenantAgents = mongoTemplate.findAll(TenantAgent.class);
        return tenantAgents.stream()
                .collect(Collectors.groupingBy(TenantAgent::getTenantId));

    }

    @Override
    public void deleteAgent(String agentKey) {
        Query query = new Query(Criteria.where("agentKey").is(agentKey));
        mongoTemplate.remove(query, TenantAgent.class);
    }
}
