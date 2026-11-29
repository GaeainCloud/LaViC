package com.gaea.agentpattern.dto;


import com.gaea.agent.pojo.Waypoint;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.ArrayList;
import java.util.List;

/**
 * The type Pattern way point dto.
 *
 * @Author lrr
 * @Date 2023 /12/18 13:29 实例Agent在体系推演运行中，由于会经历一定的位置路径的解算， 进而导致Gaeactor引擎进一步耦合解算感知域之间的相关关系， 因而路径对于实例Agent而言是一个重要的数据概念。实例Agent的路径更新， 主要区分为实例Agent实例化之前的路径更新和实例Agent实例化之后运行时的更新。 对于实例Agent实例化之前的路径更新，装备Agent而言，一般其位置会发生变化， 此时的waypoints的参考坐标定义为笛卡尔坐标，相对于装备的实体重心设定的偏移量坐标点， 在装备Agent实例化后，当触发任务动力学解算时会将笛卡尔坐标系的坐标转化为经纬度坐标， 进而交给实体进一步解算得到位置姿态可连续变化的信息。 对于实例Agent实例化之后的路径更新，可以参考运行样式部分的描述。
 */
@Data
@ApiModel("运行样式路径")
public class PatternWayPointDto {

    /**
     * 运行样式id
     */
    @ApiModelProperty("运行样式id")
    private String patternSig ;

    /**
     * 实例id*
     */
    @ApiModelProperty("实例id")
    private String agentId ;

    /**
     * 航路点为一key
     */
    @ApiModelProperty("航路点为一key")
    private String wpsKey = SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 航路点序列用途
     */
    @ApiModelProperty("航路点序列用途")
    private String wpsUsage = "";

    /**
     * 航路点关键字，可能用于航路点作为动作参数时的引用参数
     */
    @ApiModelProperty("航路点关键字")
    private  String wpsKeyword = "";

    /**
     * 航路点坐标参考
     */
    @ApiModelProperty("航路点坐标参考")
    private int wpsFrame = 0;

    /**
     * 航路点实际列表，每一个航路点都是一个Array（包含5个元素）
     */
    @ApiModelProperty("航路点实际列表")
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
    private String wpsPathPlanner;


    /**
     * 生成航路关联的约束围栏
     */
    @ApiModelProperty("生成航路关联的约束围栏")
    private List<Object> wpsGenFences = new ArrayList<Object>();


    /**
     * 生成航路消耗的时间
     */
    @ApiModelProperty("生成航路消耗的时间")
    private double wpsGenTimeConsumed;

    /**
     * 航路点自然语言描述
     */
    @ApiModelProperty("航路点自然语言描述")
    private List<String> wpsTalk = new ArrayList<String>();
}
