package com.gaea.doe.pojo;

import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import com.gaea.simulation.pojo.ScenarioLifecycleCtrl;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.ArrayList;
import java.util.List;

/**
 * The type Do e config.
 */
@Data
@Document(collection = "Doe") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("实验设计配置")
public class DoEConfig {
    /**
     * 实验设计指纹
     */
    @ApiModelProperty("实验设计指纹")
    @Id
    private String doeConfigSig = "doecfg_" + SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 关联想定指纹
     */
    @ApiModelProperty("关联想定指纹")
    private String attachedScenarioSig;

    /**
     * 关联的想定名称
     */
    @ApiModelProperty("关联的想定名称")
    private String scenarioName;

    /**
     * DOE主题
     */
    @ApiModelProperty("DOE主题")
    private String topic;

    /**
     * DOE背景
     */
    @ApiModelProperty("DOE背景")
    private String background;

    /**
     * DOE目的
     */
    @ApiModelProperty("DOE目的")
    private String purpose;

    /**
     * 采样方法
     * 可选的方法有;
     * 田口方法
     * 二水平K因子方法
     * 网格全因子方法
     */
    @ApiModelProperty("采样方法")
    private String samplingMethod ="田口方法";

    /**
     * 分析因子设计
     * 均匀设计
     * 相对设计
     * 自由设计
     */
    @ApiModelProperty("分析因子设计")
    private String factorDesign ="均匀设计";


    /**
     * 排优方式
     * 0: 下限
     * 1: 居中
     * 2: 上限
     */
    @ApiModelProperty("排优方式")
    private int optimizationMethod = 0;

    /**
     * 实验设计参数信息
     */
    @ApiModelProperty("实验设计参数信息")
    private List<DoEParam> doEParams;


    /**
     * 实验运行数量限制
     */
    @ApiModelProperty("实验运行数量限制,k3s同时可以运行的容器限制")
    private Integer maxSample = 1;

    /**
     *  参数选择
     */
    @ApiModelProperty("参数选择")
    private List<VarSelection> varSelections = new ArrayList<>();

    /**
     * 体系推演生命周期控制
     */
    @ApiModelProperty("体系推演生命周期控制")
    private ScenarioLifecycleCtrl scenarioLifecycleCtrls;

    /**
     * 是否单体启动
     */
    @ApiModelProperty("是否单个计算结果的doe")
    private Boolean isSingleton = false;

    /**
     * 创建用户
     */
    @ApiModelProperty("创建用户Id")
    private Audit audit;

    /**
     * 可查看的租户
     */
    @ApiModelProperty("可查看的租户Id")
    private List<String> bindTenants;

    /**
     * DoE状态
     */
    @ApiModelProperty("DoE状态")
    private String doeStatus = "Unstart";


}
