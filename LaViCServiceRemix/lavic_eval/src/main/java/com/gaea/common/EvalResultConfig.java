package com.gaea.common;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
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
@NoArgsConstructor
@AllArgsConstructor
public class EvalResultConfig {
    /**
     * 评估结果id
     */
    private String evalRsSig;


    /**
     * 运行Id
     */
    private String doeInstance;


    /**
     * 想定ID
     */
    private String scenarioSig;


    /**
     * 想定名称
     */
    private String scenarioName;


    /**
     * 运行名称
     */
    private String doeInstanceNo ="运行_1";


    /**
     * doe配置Id
     */
    private String doeConfigSig;

    /**
     * 仿真开始时间
     */
    private String simStartTime;


    /**
     * 仿真结果
     */
    private List<ConsensusParamConfig> consensusParams;


    /**
     * 时间戳
     */
    private String timestamp;




}
