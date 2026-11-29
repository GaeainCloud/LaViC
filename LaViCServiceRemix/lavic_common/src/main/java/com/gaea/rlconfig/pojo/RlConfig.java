package com.gaea.rlconfig.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.fasterxml.jackson.annotation.JsonProperty;
import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import com.google.gson.annotations.SerializedName;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.ArrayList;
import java.util.List;

/**
 * RlConfig
 * <p>
 * @author LRR
 * @since 2026/1/20
 */
@Data
@Document(collection = "RlConfig") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("强化学习")
@JsonIgnoreProperties(ignoreUnknown = true)
@NoArgsConstructor
@AllArgsConstructor
public class RlConfig {
    /**
     * 强化学习配置ID
     */
    @ApiModelProperty("强化学习配置ID")
    @Id
    private String rlConfigSig = "rl_"+ SnowflakeIdGenerator.getInstance().nextId();

    /**
     * 绑定的想定ID
     */
    @ApiModelProperty("绑定的想定ID")
    private String simulationSig;

    /**
     * 强化学习配置名称
     */
    @ApiModelProperty("强化学习配置名称")
    private String rlConfigName;

    /**
     * 强化学习配置描述
     */
    @ApiModelProperty("强化学习配置描述")
    private String rlConfigDesc;

    /**
     * 基础模型文件
     */
    @ApiModelProperty("基础模型文件")
    private String resumeModelPath;

    /**
     * 训练模式
     */
    @ApiModelProperty("训练模式")
    private int trainMode = 0;


    /**
     * 状态
     * 0 待启动（默认）
     * 1 训练中（不可再次启动）
     * 2 已完成
     */
    @ApiModelProperty("状态")
    private int status = 0;


    /**
     * 周期
     */
    @ApiModelProperty("周期")
    private int epoch = 10;


    /**
     * 局数
     */
    @ApiModelProperty("局数")
    private int episode = 100;

    /**
     * 时间步
     */
    @ApiModelProperty("时间步")
    private double timeStep = 0.1;


    /**
     * 最大步数
     */
    @ApiModelProperty("最大步数")
    private int maxStep = 1000;

    /**
     * 采样步长
     */
    @ApiModelProperty("采样步长")
    @JsonProperty("n_step")
    @SerializedName("n_step")
    private Integer nStep = 128;

    /**
     * 倍速
     */
    @ApiModelProperty("倍速")
    private Integer speed;


    /**
     * 学习率
     */
    @ApiModelProperty("学习率")
    private double learningRate = 0.01;

    /**
     * 学习率是否可调整
     */
    @ApiModelProperty("学习率是否可调整")
    private boolean autoAdjust = true;

    /**
     * 算法选择
     */
    @ApiModelProperty("算法选择")
    private String algorithmName = "PPO";

    /**
     * 是否无图形界面运行
     */
    @ApiModelProperty("是否无图形界面运行")
    private boolean headless = false;

    /**
     * 预估训练时间
     */
    @ApiModelProperty("预估训练时间/秒")
    private double estimatedTime = 0;

    /**
     * 预估内存
     */
    @ApiModelProperty("预估内存/GB")
    private double estimatedMemory = 0;


    /**
     * 观测空间配置
     */
    @ApiModelProperty("观测空间配置")
    private List<RlObservationSpace> observationSpace = new ArrayList<>();

    /**
     * 观测空间维度
     */
    @ApiModelProperty("观测空间维度")
    private int observationSpaceDimension;



    /**
     * 动作空间配置
     */
    @ApiModelProperty("动作空间配置")
    private List<RlActionSpace> actionSpace = new ArrayList<>();


    /**
     * 动作空间维度
     */
    @ApiModelProperty("动作空间维度")
    private int actionSpaceDimension;



    /**
     * 终止条件配置
     */
    @ApiModelProperty("终止条件配置")
    private RlTerminationCondition terminationCondition;

    /**
     * 数据预处理配置
     */
    @ApiModelProperty("数据预处理配置")
    private RlDataPreprocess dataPreprocess;

    /**
     * 自定义奖励函数
     */
    @ApiModelProperty("自定义奖励函数")
    private List<String> rewardScript;


    /**
     * 创建人、创建时间、修改人、修改时间等信息（同GAEALaViC）
     */
    @ApiModelProperty("创建人、创建时间、修改人、修改时间等信息（同GAEALaViC）")
    private Audit audit;

    /**
     * 模型路径
     */
    @ApiModelProperty("模型路径")
    @JsonProperty("model_url")
    private String modelUrl;

}
