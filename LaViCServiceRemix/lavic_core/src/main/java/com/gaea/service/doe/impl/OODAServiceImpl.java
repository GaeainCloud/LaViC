package com.gaea.service.doe.impl;

import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.agentinst.dto.AgentInstanceDto;
import com.gaea.agentinst.pojo.AgentInstance;
import com.gaea.doe.neo4j.*;
import com.gaea.service.doe.OODAService;
import com.gaea.util.neo4j.Neo4jUtils;
import org.springframework.beans.BeanUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.*;
import java.util.stream.Collectors;

/**
 * The type Ooda service.
 */
@Service
public class OODAServiceImpl implements OODAService {
    @Autowired
    private MongoTemplate mongoTemplate;


    @Override
    public void saveBatch(Set<OODATriangle> oodaRing) {
        ;
        System.out.println(oodaRing.size());
        for (OODATriangle oodaTriangle : oodaRing) {
            List<Long> nodeIds = oodaTriangle.getNodeIds();
            Query query = new Query(Criteria.where("recordSig").is(oodaTriangle.getRecordSig()).and("nodeIds").all(nodeIds));
            OODATriangle triangle = mongoTemplate.findOne(query, OODATriangle.class);
            if (triangle == null) {
                mongoTemplate.save(oodaTriangle);
            }
        }
    }

    @Override
    public void updateBatch(Set<OODATriangle> oodaRing) {
        for (OODATriangle oodaTriangle : oodaRing) {
            List<Long> nodeIds = oodaTriangle.getNodeIds();
            Query query = new Query(Criteria.where("recordSig").is(oodaTriangle.getRecordSig()).and("nodeIds").all(nodeIds));

            OODATriangle triangle = mongoTemplate.findOne(query, OODATriangle.class);
            if (triangle != null) {

                // 更新 snapshot 属性
                Map<String, String> snapshot = triangle.getSnapshot();
                snapshot.putAll(oodaTriangle.getSnapshot());
                triangle.setSnapshot(snapshot);

                // 保存更新后的文档
                mongoTemplate.save(triangle);
            } else {
                // 如果不存在，则保存新的 OODATriangle 对象
                mongoTemplate.save(oodaTriangle);
            }
        }
    }

    @Override
    public List<OODATriangle> getOODAByDoEAndCopy(String recordSig) {
        Query query = new Query(Criteria.where("recordSig").is(recordSig));
        Set<OODATriangle> liveOodaRing = Neo4jUtils.getOODARing(recordSig);
        if (!liveOodaRing.isEmpty()) {
            updateBatch(liveOodaRing);
            return mongoTemplate.find(query, OODATriangle.class);
        }

        return mongoTemplate.find(query, OODATriangle.class);
    }

    @Override
    public Set<String> getSimTimeByDoEAndCopy(String recordSig, String oodaSig) {
        Query query = new Query(
                Criteria
                        .where("recordSig")
                        .is(recordSig).and("_id")
                        .is(oodaSig));
        OODATriangle oodaTriangles = mongoTemplate.findOne(query, OODATriangle.class);

        Map<String, String> snapshot = oodaTriangles.getSnapshot();
        Set<String> simTimes = snapshot.keySet();

        return simTimes;
    }

    @Override
    public String getOODABySimTime(String recordSig, String oodaSig, Double simTime) {
        Query query = new Query(
                Criteria
                        .where("recordSig")
                        .is(recordSig)
                        .and("_id")
                        .is(oodaSig));
        OODATriangle oodaTriangles = mongoTemplate.findOne(query, OODATriangle.class);

        Map<String, String> snapshot = oodaTriangles.getSnapshot();
        String ooda = snapshot.get(simTime);

        return ooda;
    }

    @Override
    public CombatMetric getCombat(List<OODATriangle> ooda, String iffcode, Boolean isLeader) {

        CombatMetric combatMetric = new CombatMetric();
        List<Map<String, String>> collect = ooda.stream()
                .map(OODATriangle::getSnapshot)
                .collect(Collectors.toList());

        List<String> allSnap = collect.stream()
                .flatMap(map -> map.values().stream()) // 将所有map的values扁平化为一个流
                .collect(Collectors.toList());

        //返回的Map 贡献率
        Map<Long, Integer> countSums = new HashMap<>();

        //将ooda字符串转换为对象
        ObjectMapper mapper = new ObjectMapper();
        try {
            OODASnapshot maxSimTimeSnapshot = null;
            Double maxSimTime = null;
            int totalCount = 0;
            for (String snapshot : allSnap) {
                OODASnapshot oodaSnapshot = mapper.readValue(snapshot, OODASnapshot.class);
                Double simTime = oodaSnapshot.getSimTime();
                Set<Neo4jRelationShip> relationShips = oodaSnapshot.getRelationShips();

                for (Neo4jRelationShip relationship : relationShips) {
                    Long startId = relationship.getStart();
                    NeoRelationshipProperty property = relationship.getProperties();
                    if (property != null) {
                        int count = property.getCount();
                        totalCount += count;
                        countSums.merge(startId, count, Integer::sum);
                    }
                }
                // 检查当前的 simTime 是否是最大的
                if (maxSimTime == null || simTime > maxSimTime) {
                    maxSimTime = simTime;
                    maxSimTimeSnapshot = oodaSnapshot; // 更新最大 simTime 对应的 OODASnapshot
                }
            }

            // 计算体系贡献率并更新Map
            Map<Long, Double> ratioMap = new HashMap<>();
            for (Map.Entry<Long, Integer> entry : countSums.entrySet()) {
                Long key = entry.getKey();
                Integer value = entry.getValue();
                double ratio = (double) value / totalCount; // 计算比率
                ratioMap.put(key, ratio); // 将比率放入新的Map
            }


            //计算战损比
            Map<String, Integer> killRadio = new HashMap<>();
            if (maxSimTimeSnapshot != null) {
                Set<Neo4jNode> nodes = maxSimTimeSnapshot.getNodes();
                //计算命中率
                Double hitRate = 0.0;
                Set<Neo4jRelationShip> relationShips = maxSimTimeSnapshot.getRelationShips();

                List<Neo4jRelationShip> newRelation = new ArrayList<>();
                List<Neo4jRelationShip> exploreRelation = new ArrayList<>();
                for (Neo4jRelationShip relationship : relationShips) {
                    String type = relationship.getType();
                    //获取所有发出的装备
                    if (type.equals("a_launch") || type.equals("a_lifeend ") || type.equals("d_handletarget")) {
                        newRelation.add(relationship);
                    }

                    //获取所有打中的装备
                    if (type.equals("a_launch") || type.equals("a_lifeend ") || type.equals("d_handletarget") || type.equals("a_explore")) {
                        exploreRelation.add(relationship);
                    }
                }

                Set<Long> validStartIds = newRelation.stream()
                        .map(relation -> relation.getStart()) // 假设 getStart() 返回关系起始节点的 ID
                        .collect(Collectors.toSet());

                Set<Long> exploreStartIds = exploreRelation.stream()
                        .map(relation -> relation.getStart()) // 假设 getStart() 返回关系起始节点的 ID
                        .collect(Collectors.toSet());

                //获取到调方视角下的命中率
                if (isLeader) {
                    hitRate = (double) (exploreRelation.size() / newRelation.size());
                } else {
                    int totalStartId = 0;
                    int exploreStartId = 0;
                    for (Neo4jNode node : nodes) {
                        Long identity = node.getIdentity();
                        // 获取某一方发出的所有节点
                        if (iffcode.equals(node.getProperties().getIffcode())) {
                            if (validStartIds.contains(identity)) {
                                totalStartId += 1;
                            }
                            if (exploreStartIds.contains(identity)) {
                                exploreStartId += 1;
                            }
                        }

                    }
                    hitRate = (double) (exploreStartId / totalStartId);

                }


                //将数据返回给前端
                combatMetric.setRatioMap(ratioMap);
                combatMetric.setKillRadio(killRadio);
                combatMetric.setHitRate(hitRate);

                return combatMetric;
            }

        } catch (Exception e) {
            e.printStackTrace();
        }

        return combatMetric;
    }

    @Override
    public List<AgentInstanceDto> getAgentInstance(List<OODATriangle> ooda, String iffcode, Boolean isLeader) {

        List<AgentInstanceDto> agentInstanceDtos = new ArrayList<>();

        List<Map<String, String>> collect = ooda.stream()
                .map(OODATriangle::getSnapshot)
                .collect(Collectors.toList());

        List<String> allSnap = collect.stream()
                .flatMap(map -> map.values().stream()) // 将所有map的values扁平化为一个流
                .collect(Collectors.toList());

        if (allSnap != null) {

            //将ooda字符串转换为对象
            ObjectMapper mapper = new ObjectMapper();
            try {
                OODASnapshot maxSimTimeSnapshot = null;
                Double maxSimTime = null;
                for (String snapshot : allSnap) {
                    OODASnapshot oodaSnapshot = mapper.readValue(snapshot, OODASnapshot.class);
                    Double simTime = oodaSnapshot.getSimTime();
                    // 检查当前的 simTime 是否是最大的
                    if (maxSimTime == null || simTime > maxSimTime) {
                        maxSimTime = simTime;
                        maxSimTimeSnapshot = oodaSnapshot; // 更新最大 simTime 对应的 OODASnapshot
                    }
                }

                if (maxSimTimeSnapshot != null) {
                    Set<Neo4jNode> nodes = maxSimTimeSnapshot.getNodes();

                    //先按照一个建制关系返回数据
                    List<AgentInstanceDto> subAgentInstances = new ArrayList<>();
                    AgentInstanceDto instanceDto = new AgentInstanceDto();
                    if (isLeader) {
                        for (Neo4jNode node : nodes) {
                            String instId = node.getProperties().getId();
                            AgentInstance instance = mongoTemplate.findById(instId,AgentInstance.class);
                            AgentInstanceDto childInstanceDto = new AgentInstanceDto();
                            if (instance.getAsmParentPath().contains("/")) {
                                BeanUtils.copyProperties(instance, childInstanceDto);
                                childInstanceDto.setHealthPoint(node.getProperties().getHeathPoints());
                                subAgentInstances.add(childInstanceDto);
                            } else {
                                BeanUtils.copyProperties(instance, instanceDto);
                                instanceDto.setHealthPoint(node.getProperties().getHeathPoints());
                            }
                        }
                        instanceDto.setSubAgentInstances(subAgentInstances);
                        agentInstanceDtos.add(instanceDto);
                    } else {
                        for (Neo4jNode node : nodes) {
                            String instId = node.getProperties().getId();
                            AgentInstance instance = mongoTemplate.findById(instId,AgentInstance.class);
                            if (iffcode.equals(instance.getIffcode())) {
                                AgentInstanceDto childInstanceDto = new AgentInstanceDto();
                                if (instance.getAsmParentPath().contains("/")) {
                                    BeanUtils.copyProperties(instance, childInstanceDto);
                                    childInstanceDto.setHealthPoint(node.getProperties().getHeathPoints());
                                    subAgentInstances.add(childInstanceDto);
                                } else {
                                    BeanUtils.copyProperties(instance, instanceDto);
                                    instanceDto.setHealthPoint(node.getProperties().getHeathPoints());
                                }
                            }
                        }
                        instanceDto.setSubAgentInstances(subAgentInstances);
                        agentInstanceDtos.add(instanceDto);
                    }
                }


                return agentInstanceDtos;
            } catch (Exception e) {
                e.printStackTrace();
            }
        }
        return null;
    }

    @Override
    public Map<String, Integer> getKillRadio(String recordSig) {

        Map<String, Integer> killRadio = new HashMap<>();

        List<Neo4jNode> nodes = Neo4jUtils.getNodes(recordSig);

        for (Neo4jNode node : nodes) {
            NeoNodeProperty property = node.getProperties();
            if (property.getHeathPoints() == 0) {
                // 如果 killRadio 中没有这个 ifcode，则添加它
                if (!killRadio.containsKey(property.getIffcode())) {
                    if (property.getIffcode() == null || property.getIffcode().equals("")) {
                        continue;
                    }
                    killRadio.put(property.getIffcode(), 1);
                } else {
                    if (property.getIffcode() == null || property.getIffcode().equals("")) {
                        continue;
                    }
                    killRadio.merge(property.getIffcode(), 1, Integer::sum);
                }
            }
        }

        return killRadio;

    }
}
