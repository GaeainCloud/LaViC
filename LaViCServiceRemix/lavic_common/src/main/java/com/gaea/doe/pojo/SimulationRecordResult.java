package com.gaea.doe.pojo;

import com.gaea.cmo.util.SnowflakeIdGenerator;
import com.gaea.eval.pojo.EvalResult;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import org.springframework.data.annotation.Id;

/**
 * SimulationRecordResult
 * <p>
 *
 * @author LRR
 * @since 2025/5/13
 */
@Data
public class SimulationRecordResult {
    /**
     * 记录Id
     */
    @ApiModelProperty("记录Id")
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
     * 评估结果
     */
    private EvalResult evalResult;



}
