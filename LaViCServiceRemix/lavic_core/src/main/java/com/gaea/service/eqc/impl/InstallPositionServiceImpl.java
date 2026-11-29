package com.gaea.service.eqc.impl;

import com.gaea.eqc.pojo.InstallPosition;
import com.gaea.service.eqc.InstallPositionService;
import com.mongodb.client.result.DeleteResult;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.data.domain.PageImpl;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.domain.Pageable;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.List;

/**
 * The type Install position service.
 */
@Service
public class InstallPositionServiceImpl implements InstallPositionService {
    @Autowired
    private MongoTemplate mongoTemplate;



    @Override
    public InstallPosition saveInstallPosition(InstallPosition installPosition) {
        return mongoTemplate.save(installPosition);
    }

    @Override
    public Page<InstallPosition> getAllInstallPosition(String pageNum, String pageSize) {
        Pageable pageable  = PageRequest.of(Integer.parseInt(pageNum) -1,Integer.parseInt(pageSize));
        Query query = new Query().with(pageable);
        List<InstallPosition> installPositions = mongoTemplate.find(query, InstallPosition.class);
        // 查询总记录数
        long total = mongoTemplate.count(Query.of(query).limit(-1).skip(-1), InstallPosition.class);

        return new PageImpl<>(installPositions, pageable, total);

    }

    @Override
    public InstallPosition getInstallPositionById(String id) {
        return mongoTemplate.findById(id, InstallPosition.class);
    }

    @Override
    public boolean deleteInstallPosition(String ispSig) {
        Query query = new Query(Criteria.where("_id").is(ispSig));
        DeleteResult result = mongoTemplate.remove(query, InstallPosition.class);
        return result.getDeletedCount()>0;
    }
}
