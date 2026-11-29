package com.gaea.doe.pojo;

import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import com.gaea.cmo.util.TimeUtil;
import com.gaea.simulation.pojo.ScenarioLifecycleCtrl;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.annotation.Transient;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.ArrayList;
import java.util.List;

/**
 * SimulationRecord
 * <p>
 *
 * @author LRR
 * @since 2025/5/7
 */
@Data
@Document(collection = "SimulationRecord") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("想定的一条运行记录")
public class SimulationRecord {
    /**
     * 记录Id
     */
    @ApiModelProperty("记录Id")
    @Id
    private String recordSig = "sr_" + SnowflakeIdGenerator.getInstance().nextId().toString();


    /**
     * 批次号
     */
    @ApiModelProperty("批次号")
    private String batchSig;

    /**
     * 记录名称
     */
    @ApiModelProperty("记录名称")
    private String recordName = "运行_1";


    /**
     * 实验设计配置指纹
     */
    @ApiModelProperty("实验设计配置指纹")
    private String attachedDoEConfigSig;

    /**
     * 想定指纹
     */
    @ApiModelProperty("想定指纹")
    private String attachedSimulationSig;

    /**
     * 想定配置
     */
    @ApiModelProperty("实验设计配置")
    private DoEConfig doe;


    /**
     * 实验设计结果
     */
    @ApiModelProperty("实验设计结果")
    private DoeResult doeResult;


    /**
     * 运行的运行状态
     */
    @ApiModelProperty("是否在运行")
    private String recordStatus = "Unstart";

    /**
     * 回放的运行状态
     */
    @ApiModelProperty("回放的运行状态")
    private String reviewerStatus = "Unstart";


    /**
     * 回放Id
     */
    @ApiModelProperty("回放Id")
    private String reviewId;

    /**
     * Whether the referenced replay data is currently discoverable by Gaeactor.
     */
    @Transient
    @ApiModelProperty("回放数据是否可用")
    private Boolean reviewAvailable = false;

    /**
     * 评估结果Id
     */
    @ApiModelProperty("评估结果Id")
    private String evalSig;

    /**
     * 过程性数据和回放数据所在的父级路径
     */
    @ApiModelProperty("过程性数据和回放数据所在的父级路径")
    private String rootDir;



    /**
     * processData
     */
    @ApiModelProperty("过程性数据路径")
    private String processDataUrl;


    /**
     * 日志文件数据
     */
    @ApiModelProperty("日志文件数据")
    private String logUrl;


    /**
     * 占用存储大小
     */
    @ApiModelProperty("存储大小")
    private Double storageSize;


    /**
     * 实例数量
     */
    @ApiModelProperty("实例数量")
    private Long instanceNum;


    /**
     * 启动信息
     */
    @ApiModelProperty("启动信息")
    private Audit audit;
}
