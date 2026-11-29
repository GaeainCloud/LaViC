package com.gaea.service.eval.impl;


import com.gaea.eval.pojo.EvalComponent;
import com.gaea.service.eval.EvalComponentService;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.stereotype.Service;

import java.util.List;
import java.util.Map;
import java.util.stream.Collectors;

@Service
public class EvalComponentServiceImpl implements EvalComponentService {
    @Autowired
    private MongoTemplate mongoTemplate;


    @Override
    public Map<String,List<EvalComponent>> getAllComponent() {
        List<EvalComponent> all = mongoTemplate.findAll(EvalComponent.class);

        // 根据 EvalComponent 中的 category 字段进行分类
        Map<String, List<EvalComponent>> classifiedComponents = all.stream()
                .collect(Collectors.groupingBy(EvalComponent::getComponentType));

        return classifiedComponents;
    }

    @Override
    public EvalComponent saveComponent(EvalComponent evalComponent) {
        return mongoTemplate.save(evalComponent);
    }
}
