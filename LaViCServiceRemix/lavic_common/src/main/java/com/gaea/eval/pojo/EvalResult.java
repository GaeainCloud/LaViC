package com.gaea.eval.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;

/**
 * EvalResult
 * <p>
 *
 * @author LRR
 * @since 2025/3/18
 */
@Data
@Document(collection = "EvalResult") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("仿真推演评估结果")
@JsonIgnoreProperties(ignoreUnknown = true)
@NoArgsConstructor
@AllArgsConstructor
public class EvalResult {
    /**
     * 评估结果id
     */
    @ApiModelProperty("评估结果Sig")
    @Id
    private String evalRsSig = "evalRs_" + SnowflakeIdGenerator.getInstance().nextId();


    /**
     * 运行Id
     */
    @ApiModelProperty("运行Id")
    private String recordSig;


    /**
     * 想定ID
     */
    @ApiModelProperty("想定ID")
    private String scenarioSig;


    /**
     * 想定名称
     */
    @ApiModelProperty("想定名称")
    private String scenarioName;


    /**
     * 运行名称
     */
    private String doeInstanceNo ="运行_1";


    /**
     * doe配置Id
     */
    @ApiModelProperty("doe配置Id")
    private String doeConfigSig;

    /**
     * 仿真开始时间
     */
    @ApiModelProperty("仿真开始时间")
    private String simStartTime;


    /**
     * 仿真结果
     */
    @ApiModelProperty("仿真结果")
    private List<ConsensusParamResult> consensusParams;


    /**
     * 时间戳
     */
    @ApiModelProperty("时间戳")
    private String timestamp;




}
