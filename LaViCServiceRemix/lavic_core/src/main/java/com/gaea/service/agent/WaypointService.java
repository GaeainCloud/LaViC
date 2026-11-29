package com.gaea.service.agent;


import com.gaea.agent.pojo.EntityAndWaypoint;

import java.util.List;

/**
 * The interface Waypoint service.
 *
 * @Author lrr
 * @Date 2023 /8/16 10:14
 */
public interface WaypointService {

    /**
     * 添加航点
     *
     * @param entityAndWaypoint the entity and waypoint
     * @return entity and waypoint
     */
    public EntityAndWaypoint saveWaypoint(EntityAndWaypoint entityAndWaypoint);


    /**
     * 根据指纹查询航点
     * * @param agentId
     *
     * @param waypointId the waypoint id
     * @return waypoint
     */
    public EntityAndWaypoint getWaypoint(String waypointId);


    /**
     * 删除航点
     * * @param agentId
     *
     * @param waypointId the waypoint id
     * @return the boolean
     */
    public Boolean deleteWaypoint(String waypointId);


    /**
     * 查询所有代理
     *
     * @return all waypoint
     */
    public List<EntityAndWaypoint> getAllWaypoint();
}
