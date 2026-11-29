package com.gaea.service.agent.impl;

import cn.hutool.http.HttpUtil;
import cn.hutool.json.JSONArray;
import cn.hutool.json.JSONObject;
import cn.hutool.json.JSONUtil;
import com.gaea.service.agent.TenantSimulationService;
import com.gaea.user.pojo.TenantSimulation;
import com.gaea.util.CenterUtil;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.*;

/**
 * The type Tenant simulation service.
 */
@Service
public class TenantSimulationServiceImpl implements TenantSimulationService {
    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private CenterUtil centerUtil;


    @Override
    public TenantSimulation saveTenantSimulation(TenantSimulation tenantSimulation) {
        Boolean centralServerEnable = centerUtil.centralServerEnable;

        if(centralServerEnable){
            System.out.println("添加数据到中央服务器");
            //添加用户与租户的关系到中央服务器
            String url = centerUtil.centralServerUrl + "saveTenantSim";
            System.out.println(url);
            String tenantSimulationString = JSONUtil.toJsonStr(tenantSimulation);
            HttpUtil.post(url, tenantSimulationString);
        }
        return mongoTemplate.save(tenantSimulation);
    }

    @Override
    public List<TenantSimulation> getRelationByTenant(List<String> tenantIds) {
//        findTenantSimByTenantId
        Boolean centralServerEnable = centerUtil.centralServerEnable;

        List<TenantSimulation> tenantSims = new ArrayList<>();

        if(centralServerEnable){
            //添加用户与租户的关系到中央服务器
            String url = centerUtil.centralServerUrl + "findTenantSimByTenantId";
            Map<String,Object> map = new HashMap<>();
            map.put("tenantIds",tenantIds);

            try {
                String response = HttpUtil.get(url,map);

                JSONObject jsonObject = JSONUtil.parseObj(response);
                JSONArray data = jsonObject.getJSONArray("data");
                for (int i = 0; i < data.size(); i++) {
                    JSONObject object = data.getJSONObject(i);
                    TenantSimulation tenantAgent = JSONUtil.toBean(object.toString(), TenantSimulation.class);
                    tenantSims.add(tenantAgent);
                }
            } catch (Exception e) {
                System.out.println("中央服务未开启");
            }
        }
        Query query = new Query(Criteria.where("tenantId").in(tenantIds));
        List<TenantSimulation> tenantSimulations = mongoTemplate.find(query, TenantSimulation.class);
        tenantSims.addAll(tenantSimulations);
        HashSet<TenantSimulation> uniqueTenant = new HashSet<>(tenantSims);

        return new ArrayList<>(uniqueTenant);
    }


    @Override
    public TenantSimulation getRelationByTenantAndSim(TenantSimulation sim) {
        Query query = new Query(Criteria.where("tenantId").is(sim.getTenantId()).and("simulationId").is(sim.getSimulationId()));
        return mongoTemplate.findOne(query, TenantSimulation.class);
    }
}
