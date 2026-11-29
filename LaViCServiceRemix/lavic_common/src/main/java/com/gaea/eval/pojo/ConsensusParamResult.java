package com.gaea.eval.pojo;

import io.swagger.annotations.Api;
import io.swagger.annotations.ApiModelProperty;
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
public class ConsensusParamResult {
    /**
     * 共识参数唯一标识
     */
    @ApiModelProperty
    private String consensusParamSig;

    /**
     * 共识参数关键字
     */
    @ApiModelProperty
    private String consensusParamKeyword;

    /**
     * 共识参数名称
     */
    @ApiModelProperty
    private String consensusParamName;


    /**
     * 共识参数名称国际化
     */
    @ApiModelProperty
    private String consensusParamNameI18n;

    /**
     * 描述
     */
    @ApiModelProperty("描述")
    private String explanation;


    /**
     * 共识参数结果内容
     */
    @ApiModelProperty("共识参数结果内容")
    private List<String> consensusParamResultContent;


    /**
     * 共识参数类型
     */
    @ApiModelProperty("共识参数类型")
    private String consensusParamType;

    /**
     * 共识参数单位
     */
    @ApiModelProperty("共识参数单位")
    private String consensusParamUnit;

    /**
     * 结果时间戳
     */
    @ApiModelProperty("结果时间戳")
    private String resultTimestamp;
}
