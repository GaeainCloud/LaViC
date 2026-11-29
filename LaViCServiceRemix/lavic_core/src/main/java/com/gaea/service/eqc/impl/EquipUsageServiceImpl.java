package com.gaea.service.eqc.impl;

import com.gaea.eqc.pojo.EquipUsage;
import com.gaea.service.eqc.EquipUsageService;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.data.domain.PageImpl;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.domain.Pageable;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.List;

/**
 * The type Equip usage service.
 */
@Service
public class EquipUsageServiceImpl implements EquipUsageService {
    @Autowired
    private MongoTemplate mongoTemplate;

    @Override
    public EquipUsage saveEquipUsage(EquipUsage equipUsage) {
        return mongoTemplate.save(equipUsage);
    }

    @Override
    public Page<EquipUsage> getAllEquipUsage(String pageNum, String pageSize) {
        Pageable pageable  = PageRequest.of(Integer.parseInt(pageNum) -1,Integer.parseInt(pageSize));
        Query query = new Query().with(pageable);
        List<EquipUsage> equipUsages = mongoTemplate.find(query, EquipUsage.class);
        // 查询总记录数
        long total = mongoTemplate.count(Query.of(query).limit(-1).skip(-1), EquipUsage.class);

        return new PageImpl<>(equipUsages, pageable, total);
    }

    @Override
    public EquipUsage getEquipUsageById(String id) {
        return mongoTemplate.findById(id, EquipUsage.class);
    }

    @Override
    public boolean deleteEquipUsage(String ispSig) {
        return false;
    }
}
