package com.gaea.agent.dto;


import com.gaea.agent.pojo.Waypoint;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.ArrayList;
import java.util.List;

/**
 * The type Agent waypoint dto.
 *
 * @Author lrr
 * @Date 2023 /9/21 10:15
 */
@Data
@ApiModel("Agent的路径")
public class AgentWaypointDto {
    /**
     * agentKey
     */
    @ApiModelProperty("agentKey")
    private String agentKey;

    /**
     * 航路点数据包
     */
    @ApiModelProperty("航路点数据包")
    private String wpsKey = SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 航路点序列用途
     */
    @ApiModelProperty("航路点序列用途")
    private String wpsUsage = "";


    /**
     * 航路点关键字，可能用于航路点作为动作参数时的引用参数
     */
    @ApiModelProperty("航路点关键字，可能用于航路点作为动作参数时的引用参数")
    public  String wpsKeyword  = "";

    /**
     * 航路点坐标参考
     */
    @ApiModelProperty("航路点坐标参考")
    private int wpsFrame  = 0;

    /**
     * 航路点实际列表，每一个航路点都是一个Array（包含5个元素）
     */
    @ApiModelProperty("航路点实际列表，每一个航路点都是一个Array（包含5个元素）")
    private List<Waypoint> wps = new ArrayList<Waypoint>();

    /**
     * 生成航路关联的POIs约束
     */
    @ApiModelProperty("生成航路关联的POIs约束")
    private List<Object> wpsGenPOIs = new ArrayList<Object>();

    /**
     * 路径生成器
     */
    @ApiModelProperty("路径生成器")
    private String wpsPathPlanner  = "";


    /**
     * 生成航路关联的约束围栏
     */
    @ApiModelProperty("生成航路关联的约束围栏")
    private List<Object> wpsGenFences ;


    /**
     * 生成航路消耗的时间
     */
    @ApiModelProperty("生成航路消耗的时间")
    private int wpsGenTimeConsumed  = 0;

    /**
     * 航路点自然语言描述
     */
    @ApiModelProperty("航路点自然语言描述")
    private List<String> wpsTalk = new ArrayList<String>();
}
