package com.gaea.service.agent.impl;

import com.gaea.agent.pojo.EntityAndWaypoint;
import com.gaea.service.agent.WaypointService;
import com.mongodb.client.result.UpdateResult;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.data.mongodb.core.query.Update;
import org.springframework.stereotype.Service;

import java.util.List;

/**
 * The type Waypoint service.
 *
 * @Author lrr
 * @Date 2023 /8/16 10:15
 */
@Service
public class WaypointServiceImpl implements WaypointService {

    @Autowired
    private MongoTemplate mongoTemplate;


    /**
     * 添加航点
     * @param entityAndWaypoint
     * @return
     */
    @Override
    public EntityAndWaypoint saveWaypoint(EntityAndWaypoint entityAndWaypoint) {
        return  mongoTemplate.save(entityAndWaypoint);
    }


    /**
     * 查询航点
     * @param waypointId
     * @return
     */
    @Override
    public EntityAndWaypoint getWaypoint(String waypointId) {
        Query query=new Query(Criteria.where("isDel")
                .is(false)
                .and("id").is(waypointId)
        );

        return mongoTemplate.findById(query, EntityAndWaypoint.class);
    }


    /**
     * 删除航点
     * @param waypointId
     * @return
     */
    @Override
    public Boolean deleteWaypoint(String waypointId) {
        Query query=new Query(Criteria
                .where("id").is(waypointId)
        );
        Update update = Update.update("isDel", true);
        UpdateResult upsert = mongoTemplate.upsert(query, update, EntityAndWaypoint.class);
        return upsert.getModifiedCount()>0;
    }


    /**
     * 查询所有航点
     * @return
     */
    @Override
    public List<EntityAndWaypoint> getAllWaypoint() {
        Query query=new Query(Criteria.where("del").is(false));
        return mongoTemplate.find(query, EntityAndWaypoint.class);
    }




}
