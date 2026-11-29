package com.gaea.eval.pojo;

import lombok.Data;

import java.util.List;

/**
 * ConsensusParamResult
 * <p>
 *
 * @author LRR
 * @since 2025/3/18
 */
@Data
public class ConsensusParamConfig {
    /**
     * 共识参数唯一标识
     */
    private String consensusParamSig;

    /**
     * 共识参数关键字
     */
    private String consensusParamKeyword;

    /**
     * 共识参数名称
     */
    private String consensusParamName;


    /**
     * 共识参数名称国际化
     */
    private String consensusParamNameI18n;

    /**
     * 描述
     */
    private String explanation;


    /**
     * 共识参数结果内容
     */
    private List<String> consensusParamResultContent;


    /**
     * 共识参数类型
     */
    private String consensusParamType;

    /**
     * 共识参数单位
     */
    private String consensusParamUnit;

    /**
     * 结果时间戳
     */
    private String resultTimestamp;
}
