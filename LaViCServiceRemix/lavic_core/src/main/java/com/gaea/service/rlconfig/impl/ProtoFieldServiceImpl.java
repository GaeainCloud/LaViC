package com.gaea.service.rlconfig.impl;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.rlconfig.pojo.ProtoField;
import com.gaea.service.rlconfig.ProtoFieldService;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.PageImpl;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.domain.Pageable;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.List;

/**
 * ProtoServiceImpl
 * <p>
 * @author LRR
 * @since 2026/1/21
 */
@Service
public class ProtoFieldServiceImpl implements ProtoFieldService {
    @Autowired
    private MongoTemplate mongoTemplate;

    /**
     * 分页查询所有的参数
     * @param protoName
     * @param fieldName
     * @param pageNum
     * @param pageSize
     * @return
     */
    @Override
    public ResponseResult getAllProtoField(String protoName, String fieldName, String pageNum, String pageSize) {
        Criteria criteria = new Criteria();
        if (protoName != null && !protoName.equals("")) {
            criteria.and("proto").in(protoName);
        }
        if (fieldName != null && !fieldName.equals("")) {
            criteria.and("field").regex(".*" + fieldName + ".*");
        }

        Query query = new Query(criteria);
        long total = mongoTemplate.count(query, ProtoField.class);

        Pageable pageable = PageRequest.of(Integer.valueOf(pageNum) - 1, Integer.valueOf(pageSize));
        query.with(pageable);

        List<ProtoField> fields = mongoTemplate.find(query, ProtoField.class);

        PageImpl<ProtoField> protoFields = new PageImpl<>(fields, pageable, total);


        return ResponseResult.success(protoFields);
    }

    /**
     * 根据fieldSig获取protoField
     * @param fieldSig
     * @return
     */
    @Override
    public ResponseResult getProtoFieldById(String fieldSig) {
        ProtoField field = mongoTemplate.findById(fieldSig, ProtoField.class);
        return ResponseResult.success(field);
    }

    /**
     * 添加参数
     * @param protoField
     * @return
     */
    @Override
    public ResponseResult saveField(ProtoField protoField) {
        protoField = mongoTemplate.save(protoField);
        return ResponseResult.success(protoField);
    }

    /**
     * 更新参数
     * @param protoField
     * @return
     */
    @Override
    public ResponseResult updateField(ProtoField protoField) {
        protoField = mongoTemplate.save(protoField);
        return ResponseResult.success(protoField);
    }
}
