package com.gaea.service.doe.impl;

import com.gaea.doe.pojo.DoeInstanceConnect;
import com.gaea.service.doe.DoeInstanceConnectService;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.List;
import java.util.stream.Collectors;

@Service
public class DoeInstanceConnectServiceImpl implements DoeInstanceConnectService {

    @Autowired
    private MongoTemplate mongoTemplate;

    @Override
    public DoeInstanceConnect saveConnect(DoeInstanceConnect connect) {
        System.out.println("保存连接信息");
        return mongoTemplate.save(connect);
    }

    @Override
    public void removeBySim(String simulationSig, String recordSig) {
        Query query;
        if (recordSig != null && !recordSig.isEmpty()) {
            // recordSig is unique id, delete by id first.
            query = new Query(Criteria.where("_id").is(recordSig));
        } else {
            query = new Query(Criteria.where("scenarioSig").is(simulationSig));
        }
        mongoTemplate.remove(query, DoeInstanceConnect.class);
    }

    @Override
    public List<DoeInstanceConnect> getConnectBySim(String simulationSig, String recordSig) {
        Query query = new Query(Criteria.where("scenarioSig").is(simulationSig));
        if (recordSig != null) {
            query.addCriteria(Criteria.where("_id").is(recordSig));
        }
        return mongoTemplate.find(query, DoeInstanceConnect.class);
    }

    @Override
    public DoeInstanceConnect getConnectByReview(String reviewId) {
        Query query = new Query(Criteria.where("reviewSig").is(reviewId));
        return mongoTemplate.findOne(query, DoeInstanceConnect.class);
    }

    @Override
    public List<String> getRunningReview() {
        List<DoeInstanceConnect> connects = mongoTemplate.findAll(DoeInstanceConnect.class);
        return connects.stream()
                .map(DoeInstanceConnect::getReviewSig)
                .distinct()
                .collect(Collectors.toList());
    }

    @Override
    public List<DoeInstanceConnect> removeConnectByReview(String reviewId) {
        Query query = new Query(Criteria.where("reviewSig").is(reviewId));
        List<DoeInstanceConnect> connect = mongoTemplate.find(query, DoeInstanceConnect.class);
        mongoTemplate.remove(query, DoeInstanceConnect.class);
        return connect;
    }

    @Override
    public List<DoeInstanceConnect> getAllConnect() {
        return mongoTemplate.findAll(DoeInstanceConnect.class);
    }

    @Override
    public DoeInstanceConnect getConnectById(String recordSig) {
        return mongoTemplate.findById(recordSig, DoeInstanceConnect.class);
    }
}
