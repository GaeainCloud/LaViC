package com.gaea.agentinst.pojo;

import com.gaea.agent.pojo.*;

import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import com.gaea.model.pojo.Model;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.ArrayList;
import java.util.List;

/**
 * The type Agent instance.
 *
 * @Author lrr
 * @Date 2024 /1/19 17:10
 */
@Data
@Document(collection = "AgentInstance") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("实例")
public class AgentInstance {

    /**
     * AgentKey
     */
    @ApiModelProperty("AgentKey Agent的唯一标识")
    private String agentKey;


    /**
     * Agent描述
     */
    @ApiModelProperty("Agent描述")
    private String agentDesc = "";


    /**
     * 航路点数组
     */
    @ApiModelProperty("航路点数组")
    public List<AgentWaypoint> waypoints = new ArrayList<>();

    /**
     * 模型URL标识
     */
    @ApiModelProperty("模型路径符号")
    private List<ModelUrlSymbol> modelUrlSymbols = new ArrayList<>();



    /**
     * 实例别名
     */
    @ApiModelProperty("实例别名")
    private String instanceName;

    /**
     * 组装的父级路径
     */
    @ApiModelProperty("组装的父级路径")
    private String asmParentPath;


    /**
     * AgentId
     */
    @Id
    @ApiModelProperty("AgentId Agent实例的唯一标识")
    private String agentId = SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 实例Id
     */
    @ApiModelProperty("保留字段")
    private String agentInstId;

    /**
     * 偏移量id
     */
    @ApiModelProperty("偏移量id")
    private String agentOffsetKey;


    /**
     * Agent关键字
     */
    @ApiModelProperty("Agent关键字")
    private String agentKeyword;

    /**
     * 组装关系key
     */
    @ApiModelProperty("组装关系key")
    private String asmKey;

    /**
     * 组装关系名称
     */
    @ApiModelProperty("组装关系名称")
    private String agentName;

    @ApiModelProperty("所属阵营")
    private String agentCamp;

    /**
     * 组装关系名称翻译
     */
    @ApiModelProperty("组装关系名称翻译")
    private String agentNameI18n;

    /**
     * Agent类型
     */
    @ApiModelProperty("Agent类型")
    private String agentType;

    /**
     * 模型路径
     */
    @ApiModelProperty("模型路径")
    private String modelUrlSlim;

    /**
     * pak路径
     */
    @ApiModelProperty("pak路径")
    private String modelUrlFat;

    /**
     * pak路径
     */
    @ApiModelProperty("pak路径")
    private String modelUrlPAK="";

    /**
     * 保留路径
     */
    @ApiModelProperty("保留路径")
    private String modelUrlMedium;



    /**
     * 条令
     */
    @ApiModelProperty("条令")
    private List<Doctrine> doctrines ;

    /**
     * 敌我识别码
     * 9个整数
     * 上帝视角 000000000
     * 实例化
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
     * 时间步长倍率
     */
    @ApiModelProperty("时间步长倍率")
    private int ncycles = 1;

    /**
     * 装备Agent分类代码
     * */
    @ApiModelProperty("装备Agent分类代码")
    private List<AgentJetdsCode> agentJetdsCodes;

    /**
     * 是否为根节点
     *  0: 根节点
     *  1: 分支节点
     *  2: 叶子节点
     */
    @ApiModelProperty("是否为根节点")
    private int instanceNodeType = 2;



    /**
     * 是否可抛出
     */
    @ApiModelProperty("是否可抛出")
    private boolean freelanceable = false;


    /**
     * 抛体动力学
     */
    @ApiModelProperty("抛体动力学")
    public List<FreelanceableDynamic> freelanceableDynamics = new ArrayList<>();

    /**
     * 是否可定位
     */
    @ApiModelProperty("是否可定位")
    private boolean locatable = false;


    /**
     * 位置动力学
     */
    @ApiModelProperty("位置动力学")
    private List<Object> locatableDynamics = new ArrayList<>();


    /**
     * 是否可制导
     */
    @ApiModelProperty("是否可制导")
    private boolean navigatable = false;

    /**
     * 导引的动态/制导
     */
    @ApiModelProperty("制导动力学")
    private List<NavigatableDynamic> navigatableDynamics = new ArrayList<>();

    /**
     * 是否可以指定任务(航路)
     * 整数值
     * 0 - 表示不可运行任务
     * 1-  表示可以执行任务，但是不可导引
     * 2 - 表示可以执行任务且可以导引
     * missionable的实体有：
     * 1. 具备速度变量
     * 2. 可以执行一些特别指令，参见下文关于Missionable == True的设置*
     */
    @ApiModelProperty("是否可以指定任务(航路)")
    private boolean missionable = true;


    /**
     * 任务指令
     */
    @ApiModelProperty("任务动力学")
    public List<MissionableDynamic> missionableDynamics = new ArrayList<>();


    /**
     * 参数定义数组
     */
    @ApiModelProperty("参数定义数组")
    public List<Variable> vardefs = new ArrayList<>();


    /**
     * 变量池数组
     */
    @ApiModelProperty("变量池数组")
    private List<VarPool> varpool = new ArrayList<>();

    /**
     * 三维模型
     */
    @ApiModelProperty("三维模型")
    private Model model;


    /**
     * 建改人员建改时间
     */
    @ApiModelProperty("建改人员建改时间")
    private Audit audit;
}
