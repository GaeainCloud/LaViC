package com.gaea.agentpattern.pojo;

import com.fasterxml.jackson.annotation.JsonProperty;
import com.fasterxml.jackson.annotation.JsonPropertyOrder;
import com.gaea.agent.pojo.FreelanceableDynamic;
import com.gaea.agent.pojo.MissionableDynamic;
import com.gaea.agent.pojo.NavigatableDynamic;
import com.gaea.agentpattern.pojo.AsmOffset;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.ArrayList;
import java.util.List;

/**
 * The type Pattern agent.
 *
 * @Author lrr
 * @Date 2023 /9/7 15:22
 */
@Data
@ApiModel("运行样式中的Agent列表")
@JsonPropertyOrder({
        "agentKey", "agentId", "instanceName", "agentInstId", "agentEntityId", "agentLabel",
        "agentNote", "agentIcon", "asmParentPath", "asmOffsets", "azimuth", "speed0", "iffcode",
        "clusterCodes", "waypointsIndexActive", "waypoints", "ncycles", "freelanceable",
        "freelanceableDynamics", "locatable", "locatableDynamics", "navigatable",
        "navigatableDynamics", "missionable", "missionableDynamics", "order"
})
public class PatternAgent{

    /**
     * agent的类key，表示某一类的agent
     */
    @ApiModelProperty("agent的key，表示某一agent")
    private String agentKey;

    /**
     * agent的实例，是运行时由Gaeactor分配的id
     */
    @ApiModelProperty("agent的实例，是运行时由Gaeactor分配的id")
    private String agentId;


    /**
     * 实例别名
     */
    @ApiModelProperty("实例别名")
    private String instanceName;

    /**
     * 这个ID用于在其他的体系推演中进行引用
     */
    @ApiModelProperty("这个ID用于在其他的体系推演中进行引用")
    private String agentInstId = "";


    /**
     * 绑定实体中心的Id
     */
    @ApiModelProperty("绑定实体中心的Id")
    private String agentEntityId = "";

    /**
     * Agent标签 多个label用分号隔开
     */
    @ApiModelProperty("Agent标签")
    private String agentLabel  = "";

    /**
     * Agent描述
     */
    @ApiModelProperty("Agent描述")
    private String agentNote = "";

    /**
     * Agent图标
     */
    @ApiModelProperty("Agent图标")
    private String agentIcon = "";

    /**
     * 实例parentpath
     */
    @ApiModelProperty("实例parentpath")
    private String asmParentPath;


    /**
     * 偏移量
     */
    @ApiModelProperty("偏移量")
    private AsmOffset asmOffsets;

    /**
     * 方位角
     */
    @ApiModelProperty("方位角")
    private Double azimuth = 140.0;

    /**
     * 初始速度标量
     */
    @ApiModelProperty("初始速度标量")
    private Double speed0 = 0.0 ;

    /**
     * 敌我识别码
     * 9个整数
     * 上帝视角 000000000
     */
    @ApiModelProperty("敌我识别码")
    private String iffcode = "";


    /**
     * 群组识别码
     * 一个参与方中有多少个群组
     * 默认群组码：g#000000000
     */
    @ApiModelProperty("群组识别码")
    private List<String> clusterCodes;

    /**
     * 激活航路点列表索引
     */
    @ApiModelProperty("激活航路点列表索引")
    private Integer waypointsIndexActive = 0;


    /**
     * 航路点列表
     */
    @ApiModelProperty("航路点列表")
    private List<PatternWayPoint> waypoints =  new ArrayList<>();

    /**
     * 时间步长倍率
     */
    @ApiModelProperty("时间步长倍率")
    private int ncycles = 1;


//    /**
//     * 是否可抛出
//     */
//    @ApiModelProperty("是否可抛出")
//    private boolean freelanceable = false;
//
//
//    /**
//     * 抛体动力学
//     */
//    @ApiModelProperty("抛体动力学")
//    public List<FreelanceableDynamic> freelanceableDynamics = new ArrayList<>();
//
//    /**
//     * 是否可定位
//     */
//    @ApiModelProperty("是否可定位")
//    private boolean locatable = false;
//
//
//    /**
//     * 位置动力学
//     */
//    @ApiModelProperty("位置动力学")
//    private List<Object> locatableDynamics = new ArrayList<>();
//
//
//    /**
//     * 是否可制导
//     */
//    @ApiModelProperty("是否可制导")
//    private boolean navigatable = false;
//
//    /**
//     * 导引的动态/制导
//     */
//    @ApiModelProperty("制导动力学")
//    private List<NavigatableDynamic> navigatableDynamics = new ArrayList<>();
//
//    /**
//     * 是否可以指定任务(航路)
//     * 整数值
//     * 0 - 表示不可运行任务
//     * 1-  表示可以执行任务，但是不可导引
//     * 2 - 表示可以执行任务且可以导引
//     * missionable的实体有：
//     * 1. 具备速度变量
//     * 2. 可以执行一些特别指令，参见下文关于Missionable == True的设置*
//     */
//    @ApiModelProperty("是否可以指定任务(航路)")
//    private boolean missionable = true;
//
//
//    /**
//     * 任务指令
//     */
//    @ApiModelProperty("任务动力学")
//    public List<MissionableDynamic> missionableDynamics = new ArrayList<>();


    /**
     * 排序
     */
    @ApiModelProperty("排序")
    @JsonProperty("order")
    private long order = System.currentTimeMillis();



}
