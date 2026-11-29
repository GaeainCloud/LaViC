package com.gaea.doe.redis;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.doe.neo4j.NodeStatus;
import lombok.Data;

/**
 * The type Ooda content.
 */
@Data
@JsonIgnoreProperties(ignoreUnknown = true)
public class OODAContent {

    /**
     * 终止点目标高度
     */
    private double dst_hgt;


    /**
     * 终止点目标纬度
     */
    private double dst_lat;


    /**
     * 终止点目标经度
     */
    private double dst_lon;


    /**
     * 终止点目标参考点
     */
    private int dst_ref;


    /**
     * 终止点目标仿真时间
     */
    private double dst_sim_time;

    /**
     * 终止点生命值
     */
    private NodeStatus dst_status;


    /**
     * * 起始点目标高度
     */
    private double src_hgt;


    /**
     * * 起始点目标纬度
     */
    private double src_lat;


    /**
     * * 起始点目标经度
     */
    private double src_lon;


    /**
     * * 起始点目标参考点
     */
    private int src_ref;

    /**
     *  * 起始点目标仿真时间
     */
    private double src_sim_time;

    /**
     * 起始点生命值
     */
    private NodeStatus src_status;

    /**
     * 仿真时间
     */
    private double update_sim_time;


    /**
     * * 包生成的UTC时间
     */
    private Double update_time;

    /**
     * 物理时间
     */
    private Double update_physics_time;

    /**
     * 仿真开始的UTC时间
     */
    private Double update_utc_begin;





}
