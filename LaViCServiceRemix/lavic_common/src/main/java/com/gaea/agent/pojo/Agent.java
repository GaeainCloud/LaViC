package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.fasterxml.jackson.annotation.JsonProperty;
import com.fasterxml.jackson.annotation.JsonPropertyOrder;
import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import com.gaea.model.pojo.Model;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Set;

/**
 * Agent
 * Agent是后台通用的配置功能，内部包含一个装备的基础特性数据，
 * 类比于装备的通用平台，例如Tesla车辆通用平台，
 * 具备了一辆特斯拉汽车的绝大多数的系统功能，但是在成为交付生产的商品车之前，
 * 需要在选配单上勾选一些配置项才能成为一辆具体的车；
 * 装备实体类比于增加一个配置项基本已经可以形成一个装备实体了，
 * 例如已经在Tesla平台上勾选了一些配置项，并将这个配置项存储起来形成一个型号例如Model 3，
 * 此时就对应一个装备实体，可以认为装备实体是装备Agent加上配置项构造的结果；
 * 进而在体系仿真中，只有赋予一个装备实体Agent一个实例化的操作，
 * 令其成为一个具体的实例装备，具备一个独一无二的车架号或者序列号，
 * 这个实例才能参与到正式的体系仿真推演中。此时一个实体Agent实例化后就变成了实例Agent。
 *
 * 装备Agent的通用配置主要面向一些顶层的配置项设置，这些数据主要用于标识当前Agent的数据库中唯一性和在运行样式中的唯一性。
 * 需要指出：Agent类型主要分为两种：装备Agent和场景Agent，
 * 二者的数据结构是共用的，而区分二者的字段就是这个Agent类型字符串。当AgentType是"Instagent" - 表示装备Agent；"Scene" - "表示场景Agent"。
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@Document(collection = "Agent") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("仿真模型")
@JsonIgnoreProperties(ignoreUnknown = true)
@NoArgsConstructor
@AllArgsConstructor
@JsonPropertyOrder({
        "agentKey", "agentDesc", "entitySignature", "agentName", "agentNameI18n", "agentPath",
        "i18nLabels", "agentKeyword", "agentUsageLabel", "modelUrlSlim", "modelUrlFat",
        "modelUrlMedium", "modelUrlPAK", "modelUrlSymbols", "modelAbstracted", "clusterComms",
        "subagents", "freelanceable", "freelanceableDynamics", "locatable", "locatableDynamics",
        "navigatable", "navigatableDynamics", "missionable", "missionableDynamics", "operatable",
        "useIb", "cognitiveConfig", "stopCond", "agentType", "fldmds", "waypoints", "pois",
        "fences", "vardefs", "varpool", "axns", "tsmarks", "agentJetdsCodes", "oodas", "bts",
        "commStackConfig", "agentCamp", "agentCampName", "doctrines", "ncycles", "evalIndexes",
        "audit", "isDelete", "order"
})
public class Agent {

    /**
     * agent键
     * agentkey_12345abcde
     */
    @Id
    @ApiModelProperty("Agent唯一标识")
    private String agentKey = "AGENTKEY_" + SnowflakeIdGenerator.getInstance().nextId().toString();


    /**
     * Agent描述
     */
    @ApiModelProperty("Agent描述")
    private String agentDesc;

    /**
     * Agent核心功能
     */
    @ApiModelProperty("Agent核心功能")
    private String agentCoreFunc;

    /**
     * Agent常见搭配
     */
    @ApiModelProperty("Agent常见搭配")
    private List<AgentCommonlyUsed> agentCommonlyUsed = new ArrayList<>();

    /**
     * 使用方法介绍
     */
    @ApiModelProperty("使用方法介绍")
    private String agentUsage;

    /**
     * 视频功能展示
     */
    @ApiModelProperty("视频功能展示")
    private String agentVideoUrl;

    /**
     * 相关想定案例
     */
    @ApiModelProperty("相关想定案例")
    private List<RelatedSimulation> relatedSimulation = new ArrayList<>();


    /**
     * 实体指纹 来自实体中心
     */
    @ApiModelProperty("实体指纹, 来自实体中心")
    private String entitySignature = "";


    /**
     * agent名称
     */
    @ApiModelProperty("agent名称")
    private String agentName = "";


    /**
     * 国际化Agent名称
     * 注意此国际化的名称，可以支持加载其他的多国语言包，用于快速仿真推演*
     */
    @ApiModelProperty("国际化Agent名称")
    private String agentNameI18n = "";


    /**
     *
     */
    @ApiModelProperty("agent路径")
    private String agentPath;

    /**
     * 此标识符名称只能是字母数字下划线组成，字母开头的标识符
     * 正例：keyword, k_123456
     * 反例：1_xx, _xxx, &*(abc
     */
    @ApiModelProperty("标识符名称")
    private List<I18nLabel> i18nLabels = new ArrayList<>();

    /**
     * 标识符名称
     */
    @ApiModelProperty("标识符名称")
    public String agentKeyword = "";

    /**
     * agent标签
     */
    @ApiModelProperty("agent标签")
    private List<String> agentUsageLabel = new ArrayList<>();


    /**
     * 瘦模型（低模）精简示意作用
     */
    @ApiModelProperty("瘦的模型路径,存网页模型路径")
    private String modelUrlSlim = "";

    /**
     * `
     * 胖模型（高模）视景展示作用
     */
    @ApiModelProperty("胖的模型路径,pak存储路径")
    private String modelUrlFat = "";

    /**
     * 中等的模型路径
     */
    @ApiModelProperty("中等的模型路径")
    private String modelUrlMedium = "";

    /**
     * pak路径
     */
    @ApiModelProperty("pak路径")
    private String modelUrlPAK = "";

    /**
     * 模型URL标识
     */
    @ApiModelProperty("模型路径符号")
    private List<ModelUrlSymbol> modelUrlSymbols = new ArrayList<>();

    /**
     * 抽象模型（离散化模型）用于实体占位区域场计算使用
     */
    @ApiModelProperty("抽象模型（离散化模型）用于实体占位区域场计算使用")
    private List<ModelAbstract> modelAbstracted = new ArrayList<>();

    /**
     * 集群通信
     */
    @ApiModelProperty("集群通信")
    private ClusterComm clusterComms = new ClusterComm();


    /**
     * 子实体/子Agent
     * Agent和Agent之间的关系，拓扑关系是有向无环图（DAG, Directed Acyclic Graph)，表达了一个没有循环父子关系的拓扑结构。
     * 装备的子级实体只能是装备，而场景Agent的子级实体可以是装备Agent或场景Agent。父级实体和字节实体的关系，可以是组装关系或者不是。
     * 例如标准III弹是安装在是宙斯盾舰的某个偏移位置上构成组装关系的子级实体，
     * AN/SPY-1-X波段雷达是组装在宙斯盾舰上有确定偏移量关系构成组装父子关系，
     * 例如一名战士是一个排的士兵不存在与排建制的确定坐标位置的偏移量因而不是组装关系而只是建制关系。
     */
    @ApiModelProperty("子实体/子Agent")
    private List<SubAgent> subagents = new ArrayList<>();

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
     * 是否可以发送操作指令
     * 整数值
     * 0 - 表示不可互操作
     * 1 - 表示可以互操作*
     */
    @ApiModelProperty("是否可以发送操作指令")
    private boolean operatable = true;


    /**
     * 开启情报板的实体，将会整体呈现当前实体感知到信息的整体态势，这个态势呈现对于预警机实体、盾舰实体、地面指挥所实体、航路实体上的情报呈现业务有重要意义
     * 情报板也是实现目标通信和消息下发的重要数据中转站，也是完成后续数据融合的情报中转站
     */
    @ApiModelProperty("开启情报板的实体")
    private boolean useIb = false;


    /**
     * 认知域
     */
    @ApiModelProperty("认知域")
    public CognitiveConfig cognitiveConfig = new CognitiveConfig();

    /**
     * 保存停止条件数据
     */
    @ApiModelProperty("保存停止条件数据")
    private StopCond stopCond = new StopCond();

    /**
     * Agent类型
     */
    @ApiModelProperty("Agent类型")
    private String agentType = "";


    /**
     * 已经导入的感知组件Id
     */
    @ApiModelProperty("已经导入的感知组件Id")
    public Set<String> smdComponentKey = new HashSet<>();

    /**
     * 感知域数组
     */
    @ApiModelProperty("感知域数组")
    public List<Fldmd> fldmds = new ArrayList<>();

    /**
     * 航路点数组
     */
    @ApiModelProperty("航路点数组")
    public List<AgentWaypoint> waypoints = new ArrayList<>();

    /**
     * 兴趣点列表
     */
    @ApiModelProperty("兴趣点列表")
    public List<Poi> pois = new ArrayList<>();


    /**
     * 约束围栏
     */
    @ApiModelProperty("约束围栏")
    public List<Fence> fences = new ArrayList<>();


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
     * 动作数组
     */
    @ApiModelProperty("动作数组")
    public List<Action> axns = new ArrayList<>();


    /**
     * 时空标注
     * 时空标注字段用于在实体或实例字段上标注几何数据，呈现在前台
     */
    @ApiModelProperty("时空标注")
    private List<TimeSpaceMark> tsmarks = new ArrayList<>();


    /**
     * 装备Agent分类代码
     */
    @ApiModelProperty("装备Agent分类代码")
    private List<AgentJetdsCode> agentJetdsCodes = new ArrayList<>();

    /**
     * OODA数组
     */
    @ApiModelProperty("OODA数组")
    private List<OODA> oodas = new ArrayList<>();


    /**
     * 行为树数组
     */
    @ApiModelProperty("行为树数组")
    private List<BehaviorTree> bts = new ArrayList<>();

    /**
     * 协议栈配置
     */
    @ApiModelProperty("协议栈配置")
    private CommStackConfig commStackConfig = new CommStackConfig();


    /**
     * 所属阵营
     * NPC
     * GOD
     * RED
     * BLUE
     * YELLOW
     * GREEN
     * WHITE
     * BLACK
     */
    @ApiModelProperty("所属阵营")
    private String agentCamp = "NPC";


    /**
     * 所属阵营
     * 红方
     * 蓝方
     * 等
     */
    @ApiModelProperty("所属阵营名字")
    private String agentCampName;


    /**
     * 条令
     * 实例化时会把默认的条令带给实例
     * 实例修改不影响agent中默认的实例
     */
    @ApiModelProperty("条令")
    public List<Doctrine> doctrines = new ArrayList<>();


    /**
     * 时间步长倍率
     */
    @ApiModelProperty("时间步长倍率")
    private int ncycles = 1;


    /**
     * 评估指标列表
     */
    @ApiModelProperty("评估指标列表")
    private List<EvalIndex> evalIndexes = new ArrayList<>();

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

    /**
     * 是否删除
     */
    @ApiModelProperty("是否删除")
    @JsonProperty("isDelete")
    private boolean isDelete = false;

    /**
     * 排序
     */
    @ApiModelProperty("排序")
    @JsonProperty("order")
    private long order = System.currentTimeMillis();


    /**
     * Agent标签
     * 0 我的模型
     * 1 仿真模型（案例模型）
     */
    @ApiModelProperty("Agent标签")
    private int agentTag;


    /**
     * 使用数量
     */
    @ApiModelProperty("使用数量")
    private int useCount = 0;


    /**
     * 业务类型
     * 海 0
     * 陆 1
     * 空 2
     * 天 3
     * 网 4
     * 其他 5
     */
    @ApiModelProperty("业务类型")
    private String businessType;
}