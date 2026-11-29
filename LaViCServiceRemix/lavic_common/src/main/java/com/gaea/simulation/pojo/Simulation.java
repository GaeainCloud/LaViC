package com.gaea.simulation.pojo;

import
com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.agent.pojo.I18nLabel;
import com.gaea.agentinst.pojo.Formation;
import com.gaea.build.BuildAgent;
import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.pojo.SimulationStatus;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import com.gaea.elevation.pojo.ElevationAsset;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.io.Serializable;
import java.util.ArrayList;
import java.util.List;
/**
 * The type Simulation.
 *
 * @Author lrr
 * @Date 2024 /1/27 18:08
 */
@Data
@Document(collection = "Simulation") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("体系推演对象")
@JsonIgnoreProperties(ignoreUnknown = true)
public class Simulation implements Serializable {

    /**
     * 体系推演指纹
     */
    @Id
    @ApiModelProperty("体系推演指纹")
    private String simulationSig = "sostep_" + SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 体系推演名称
     */
    @ApiModelProperty("体系推演名称")
    private String simulationName = "";

    /**
     * 想定图片
     */
    @ApiModelProperty("想定图片")
    private String iconUrl;



    /**
     * 体系推演英文名称
     */
    @ApiModelProperty("体系推演英文名称")
    private String simulationNameI18n = "";

    /**
     * i18n翻译标签
     */
    @ApiModelProperty("i18n翻译标签")
    private I18nLabel i18nLabels = new I18nLabel();

    /**
     * 是否被选中
     */
    @ApiModelProperty("是否被选中")
    private boolean selected = false;

    /**
     * 选中人Id
     */
    @ApiModelProperty("选中人Id")
    private List<String> selectedUser;

    /**
     * 想定运行状态
     */
    @ApiModelProperty("想定运行状态")
    private String simulationStatus = SimulationStatus.UNSTART;

    /**
     * 想定启动方式
     */
    @ApiModelProperty("想定启动方式")
    private String simulationRunType = "";

    /**
     * 体系推演描述
     */
    @ApiModelProperty("体系推演描述")
    private String simulationNote = "";

    /**
     * 体系推演描述引文
     */
    @ApiModelProperty("体系推演描述引文")
    private String simulationNoteI18n = "";

    /**
     * 运行样式引用集合
     */
    @ApiModelProperty("运行样式引用集合")
    private List<RunningPattern> runningPatterns;


    /**
     * 体系推演导入器
     */
    @ApiModelProperty("体系推演导入器")
    private SimulationImport simulationImport;

    /**
     * 体系推演生命周期控制
     */
    @ApiModelProperty("体系推演生命周期控制")
    private ScenarioLifecycleCtrl scenarioLifecycleCtrls;


    @ApiModelProperty("创建信息")
    private Audit audit;

    /**
     * 可查看的租户
     */
    @ApiModelProperty("可查看的租户Id")
    private List<String> bindTenants;

    /**
     * 编队副本信息
     */
    @ApiModelProperty("编队副本信息")
    private List<Formation> formations = new ArrayList<Formation>();

    /**
     * 评估体系指纹
     */
    @ApiModelProperty("评估体系指纹")
    private List<String> evalSysPlanSigs;

    /**
     * 评估模板
     */
    @ApiModelProperty("评估模板")
    private EvalTemplate evalTemplate;

    /**
     * 气象模型
     */
    @ApiModelProperty("气象模型")
    private List<WeatherModel> weatherModel;

    /**
     * 建筑列表
     */
    @ApiModelProperty("建筑列表")
    private List<BuildAgent> buildings;

    /** 当前想定选用的高程资产。文件仍由独立高程资产库管理。 */
    @ApiModelProperty("想定高程资产列表")
    private List<ElevationAsset> elevationAssets = new ArrayList<>();


    /**
     * 版本
     */
    @ApiModelProperty("版本")
    private String version;


    /**
     * 航班计划表的id
     */
    @ApiModelProperty("航班计划表的id")
    private String flightScheduleId;


    @ApiModelProperty("修改人")
    private String updateUser;

    @ApiModelProperty("修改时间")
    private String updateTime;


    /**
     * Agent标签
     * 0 我的想定
     * 1 想定案例
     */
    @ApiModelProperty("想定标签")
    private Integer simulationTag;


    /**
     * 使用数量
     */
    @ApiModelProperty("使用数量")
    private int useCount = 0;


    /**
     * 业务类型
     * 军事 0
     * 民用 1
     * 其他 2
     */
    @ApiModelProperty("业务类型")
    private String businessType;

}
