package com.gaea.service.agent.impl;


import com.gaea.agent.pojo.Agent;
import com.gaea.agentinst.dto.FormationDto;
import com.gaea.agentinst.dto.FormationMemberDto;
import com.gaea.agentinst.pojo.Formation;
import com.gaea.agentinst.pojo.FormationMember;
import com.gaea.doe.gaeactor.Formations;
import com.gaea.service.agent.FormationService;
import com.gaea.simulation.pojo.*;
import com.mongodb.client.result.DeleteResult;
import org.springframework.beans.BeanUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.data.domain.PageImpl;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.domain.Pageable;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.ArrayList;
import java.util.Iterator;
import java.util.List;
import java.util.stream.Collectors;

/**
 * The type Formation service.
 */
@Service
public class FormationServiceImpl implements FormationService {
    @Autowired
    private MongoTemplate mongoTemplate;

    /**
     * 添加编队编成信息
     *
     * @param formation
     * @return
     */
    @Override
    public Formation saveFormation(Formation formation) {
        return mongoTemplate.save(formation);
    }
    
    /**
     * 删除编队编成信息
     *
     * @param formationSig
     * @return
     */
    @Override
    public boolean deleteFormation(String formationSig) {
        Formation formation = mongoTemplate.findById(formationSig, Formation.class);
        System.out.println(formation);
        if(formation==null){
            return false;
        }

        DeleteResult remove = mongoTemplate.remove(formation);

        return remove.getDeletedCount() > 0;
    }

    /**
     * 查询所有的编队编成信息
     *
     * @return
     */
    @Override
    public Page<Formation> getAllFormation(Integer formationPattern,String formationName, String pageNum, String pageSize) {
        Query query = new Query();
        if(formationPattern!=null){
            query.addCriteria(Criteria.where("formationPattern").is(formationPattern));
        }

        if(formationName!=null &&!formationName.equals("")){
            query.addCriteria(Criteria.where("formationName").regex(".*" + formationName + ".*"));
        }


        Pageable pageable = PageRequest.of(Integer.valueOf(pageNum) - 1, Integer.valueOf(pageSize));
        query.with(pageable);

        List<Formation> formations = mongoTemplate.find(query, Formation.class);
        long total = mongoTemplate.count(Query.of(query).limit(-1).skip(-1), Formation.class);
        return new PageImpl<>(formations,pageable,total);
    }

    /**
     * 根据Id查询编队编成信息
     *
     * @param formationSig
     * @return
     */
    @Override
    public Formation getFormationById(String formationSig) {
        return mongoTemplate.findById(formationSig, Formation.class);
    }


    /**
     * 向某一个编队编成中导入装备
     *
     * @param member
     * @return
     */
    @Override
    public Formation saveMember(FormationMemberDto member) {
        String formationSig = member.getFormationSig();
        Formation formation = getFormationById(formationSig);
        if (formation != null) {
            List<FormationMember> formationMembers = formation.getFormationMembers();
            if (formationMembers == null) {
                formationMembers = new ArrayList<>();
            }
            FormationMember formationMember = new FormationMember();
            BeanUtils.copyProperties(member, formationMember);
            //设置索引
            formationMember.setMemberIndex(formationMembers.size());
            formationMembers.add(formationMember);
            formation.setFormationMembers(formationMembers);
        }

        formation = mongoTemplate.save(formation);
        return formation;
    }


    /**
     * 从某一个编队编成中删除装备
     *
     * @param formationSig
     * @param memberId
     * @return
     */
    @Override
    public Formation deleteMember(String formationSig, String memberId) {
        Formation formation = getFormationById(formationSig);
        if (formation != null) {
            List<FormationMember> formationMembers = formation.getFormationMembers();
            Iterator<FormationMember> iterator = formationMembers.iterator();
            while (iterator.hasNext()) {
                FormationMember formationMember = iterator.next();
                if (formationMember.getAgentId().equals(memberId)) {
                    iterator.remove();
                    break;
                }
            }
            formation.setFormationMembers(formationMembers);
        }
        formation = mongoTemplate.save(formation);
        return formation;
    }


    /**
     * 根据实例Id获取编队信息
     * @return
     */
    @Override
    public List<FormationDto> getFormationByAgentId(String agentId, String simulationSig) {
        List<FormationDto> formationDtos = new ArrayList<>();
        Query query = new Query(Criteria.where("formationMembers.agentId").is(agentId));
        List<Formation> formations = mongoTemplate.find(query, Formation.class);

        for (Formation formation : formations) {
            List<FormationMember> formationMembers = formation.getFormationMembers();
            List<String> agentIds = formationMembers.stream()
                    .map(FormationMember::getAgentId)
                    .collect(Collectors.toList());
            Query query1 = new Query(Criteria.where("runningPatterns.patternAgentUpdates.patternAgentInstId").in(agentIds));
            List<Simulation> simulations = mongoTemplate.find(query1, Simulation.class);
            FormationDto formationDto = new FormationDto();
            BeanUtils.copyProperties(formation, formationDto);
            if(simulations==null || simulations.isEmpty()){
                formationDto.setImportable(true);
            }else{
                formationDto.setImportable(false);
            }
            formationDtos.add(formationDto);
        }
        return formationDtos;
    }


    /**
     * 获取编队中与想定中重复的实例ID
     * @param formationSig
     * @param simulationSig
     * @return
     */
    @Override
    public List<FormationMember> getRepeatedAgentInst(String formationSig, String simulationSig) {
        List<FormationMember> members = new ArrayList<FormationMember>();
        Formation formation = mongoTemplate.findById(formationSig, Formation.class);
        Simulation simulation = mongoTemplate.findById(simulationSig,Simulation.class);
        List<FormationMember> formationMembers = formation.getFormationMembers();
        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();
        // 使用流API来收集所有agentId
        List<String> agentIds = runningPatterns.stream()
                .flatMap(runningPattern -> runningPattern.getPatternAgentUpdates().stream())
                .map(PatternAgentUpdate::getPatternAgentInstId)
                .collect(Collectors.toList());

        for (FormationMember formationMember : formationMembers) {
            if (agentIds.contains(formationMember.getAgentId())){
                members.add(formationMember);
            }
        }
        return members;
    }

    /**
     * 从所有编队中删除指定实例
     * @param agentId
     */
    @Override
    public void deleteMemberFromAllFormation(String agentId) {
        Query query = new Query(Criteria.where("formationMembers.agentId").is(agentId));
        List<Formation> formations = mongoTemplate.find(query, Formation.class);
        for (Formation formation : formations) {
            if (formation != null) {
                List<FormationMember> formationMembers = formation.getFormationMembers();
                Iterator<FormationMember> iterator = formationMembers.iterator();
                while (iterator.hasNext()) {
                    FormationMember formationMember = iterator.next();
                    if (formationMember.getAgentId().equals(agentId)) {
                        iterator.remove();
                        break;
                    }
                }
                formation.setFormationMembers(formationMembers);
            }
            formation = mongoTemplate.save(formation);
        }

    }
}
