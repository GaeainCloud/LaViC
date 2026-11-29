package com.gaea.config;

import org.bson.Document;
import org.casbin.jcasbin.model.Model;
import org.casbin.jcasbin.persist.Adapter;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;

import java.util.List;


public class MongoAdapter implements Adapter {
    private final MongoTemplate mongoTemplate;
    private final String collectionName;

    public MongoAdapter(MongoTemplate mongoTemplate, String collectionName) {
        this.mongoTemplate = mongoTemplate;
        this.collectionName = collectionName;
    }

    @Override
    public void loadPolicy(Model model) {

    }

    @Override
    public void savePolicy(Model model) {

    }

    @Override
    public void addPolicy(String sec, String ptype, List<String> rule) {
        Document doc = new Document("ptype", ptype);
        for (int i = 0; i < rule.size(); i++) {
            doc.append("v" + (i + 1), rule.get(i));
        }
        mongoTemplate.save(doc, collectionName);
    }

    @Override
    public void removePolicy(String sec, String ptype, List<String> rule) {
        Document doc = new Document("ptype", ptype);
        for (int i = 0; i < rule.size(); i++) {
            doc.append("v" + (i + 1), rule.get(i));
        }
        mongoTemplate.remove(new Query(Criteria.where("ptype").is(ptype).andOperator(Criteria.where("v1").is(rule.get(0)), Criteria.where("v2").is(rule.get(1)))), collectionName);
    }

    @Override
    public void removeFilteredPolicy(String sec, String ptype, int fieldIndex, String... fieldValues) {

    }
}