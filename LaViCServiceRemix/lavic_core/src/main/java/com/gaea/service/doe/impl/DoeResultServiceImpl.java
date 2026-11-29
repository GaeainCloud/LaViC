package com.gaea.service.doe.impl;

import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.AuditUtil;
import com.gaea.doe.dto.DoeResultDto;
import com.gaea.doe.pojo.DoEConfig;
import com.gaea.doe.pojo.DoeResult;
import com.gaea.service.doe.DoeResultService;
import com.gaea.user.pojo.LoginUser;
import com.gaea.util.CommonUtil;
import com.mongodb.client.result.DeleteResult;
import org.springframework.beans.BeanUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.*;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.ArrayList;
import java.util.Comparator;
import java.util.List;

/**
 * The type Doe instance service.
 */
@Service
public class DoeResultServiceImpl implements DoeResultService {
    @Autowired
    private MongoTemplate mongoTemplate;




    /**
     * 根据配置id查询运行实例
     *
     * @param pageNum
     * @param pageSize
     * @param doeSig
     * @return
     */
    @Override
    public Page<DoeResultDto> getDoeResultByConfig(String pageNum, String pageSize, String doeSig) {
        Pageable pageable = PageRequest.of(Integer.valueOf(pageNum) - 1, Integer.valueOf(pageSize));
        Query query = new Query().with(pageable);
        Query queryCount = new Query();

        if (doeSig != null && !doeSig.equals("") && !doeSig.equals("null")) {
            //设置查询条件
            query.addCriteria(Criteria.where("attachedDoEConfigSig").is(doeSig));
            queryCount.addCriteria(Criteria.where("attachedDoEConfigSig").is(doeSig));
        }

        // 查询分页数据
        List<DoeResult> doeResults = mongoTemplate.find(query, DoeResult.class);

        // 查询总记录数
        long total = mongoTemplate.count(queryCount, DoeResult.class);

        List<DoeResultDto> doeResultDtos = new ArrayList<>();

        for (DoeResult doeResult : doeResults) {
            //启动容器
            DoeResultDto doeResultDto = new DoeResultDto();
            BeanUtils.copyProperties(doeResult, doeResultDto);
            doeResultDtos.add(doeResultDto);
        }


        // 创建并返回Page对象
        return new PageImpl<>(doeResultDtos, pageable, total);
    }


    /**
     * 添加运行实例*
     *
     * @param doeResult
     * @return
     */
    @Override
    public DoeResult saveDoeResult(DoeResult doeResult) {
        return mongoTemplate.save(doeResult);
    }

    /**
     * 清空某一配置项下的所有运行*
     *
     * @param doeSig
     */
    @Override
    public void deleteDoeResultByConfig(String doeSig) {
        Query query = new Query();

        //设置查询条件
        query.addCriteria(Criteria.where("attachedDoEConfigSig").is(doeSig));

        // 查询分页数据
//        List<DoeResult> does = mongoTemplate.find(query, DoeResult.class);

        DeleteResult remove = mongoTemplate.remove(query, DoeResult.class);
    }


    /**
     * 根据配置查询所有运行*
     *
     * @param doeSig
     * @return
     */
    @Override
    public List<DoeResult> getAllDoeResultByConfig(String doeSig) {

        Query query = new Query(Criteria.where("attachedDoEConfigSig").is(doeSig));

        // 查询分页数据
        List<DoeResult> does = mongoTemplate.find(query, DoeResult.class);

        // 创建并返回Page对象
        return does;
    }


    /**
     * 根据id查询运行实例
     *
     * @param doeInstSig
     * @return
     */
    @Override
    public DoeResult getDoeResultById(String doeInstSig) {
        return mongoTemplate.findById(doeInstSig, DoeResult.class);
    }


    /**
     * 批量删除运行
     *
     * @param doeInstSiglist
     */
    @Override
    public void deleteBatch(List<String> doeInstSiglist) {
        // Create a query to find documents where the field 'fieldName' is in doeInstSiglist
        Query query = new Query(Criteria.where("doeResultSignature").in(doeInstSiglist));

        // Execute the delete operation
        mongoTemplate.remove(query, DoeResult.class);
    }


    /**
     * 根据配置id和优化方法查询所有运行实例
     *
     * @param configId
     * @param optimizationMethod
     * @return
     */
    @Override
    public List<DoeResult> getAllDoeResultByOm(String configId, int optimizationMethod) {
        Query query = new Query(Criteria.where("attachedDoEConfigSig").is(configId));
        if (optimizationMethod == 0) {
            query.with(Sort.by(Sort.Direction.DESC, "refValue"));
        } else if (optimizationMethod == 2) {
            query.with(Sort.by(Sort.Direction.ASC, "refValue"));
        }
        // 查询分页数据
        List<DoeResult> does = mongoTemplate.find(query, DoeResult.class);

        if (optimizationMethod == 1) {
            does.sort(Comparator.comparingDouble(value -> Math.abs(value.getRefValue() - 0.5)));
        }

        // 创建并返回Page对象
        return does;
    }

    /**
     * 获取单体的DOE下的运行
     *
     * @param doeConfigSig
     * @return
     */
    @Override
    public DoeResult getSingletonDoeResult(String doeConfigSig) {
        Query query = new Query(Criteria.where("attachedDoEConfigSig").is(doeConfigSig));

        return mongoTemplate.findOne(query, DoeResult.class);
    }

    @Override
    public List<DoeResult> getDoeResultByUserId(String userId) {
        Query query = new Query(Criteria.where("audit.createdById").is(userId));
        List<DoEConfig> doEConfigs = mongoTemplate.find(query, DoEConfig.class);
        List<DoeResult> doeResults = new ArrayList<>();
        for (DoEConfig doEConfig : doEConfigs) {
            Query query1 = new Query(Criteria.where("attachedDoEConfigSig").is(doEConfig.getDoeConfigSig()));
            List<DoeResult> doeResult = mongoTemplate.find(query1, DoeResult.class);
            doeResults.addAll(doeResult);
        }

        LoginUser user = mongoTemplate.findById(userId, LoginUser.class);
        for (DoeResult doeResult : doeResults) {
            Audit audit = doeResult.getAudit();
            audit = AuditUtil.setCreateAudit(user, audit);
            doeResult.setAudit(audit);
        }

        return doeResults;
    }


}
