package com.gaea.simulation.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.ArrayList;
import java.util.List;

/**
 * The type Criterion.
 */
@Data
@ApiModel("体系推演判据")
@JsonIgnoreProperties(ignoreUnknown = true)
public class Criterion {

    /**
     * 想定开始判据列表
     */
    @ApiModelProperty("想定开始判据列表")
    private List<CriterionDetail> enteringCriterions = new ArrayList<>();


    /**
     * 想定开始判据列表结果汇总
     */
    @ApiModelProperty("想定开始判据列表结果汇总")
    private CriterionsSummary enteringCriterionsSummary = new CriterionsSummary();

    /**
     * 想定退出判据列表
     */
    @ApiModelProperty("想定退出判据列表")
    private List<CriterionDetail> exitingCriterions = new ArrayList<>();


    /**
     * 想定开始判据列表结果汇总
     */
    @ApiModelProperty("想定退出判据列表结果汇总")
    private CriterionsSummary exitingCriterionsSummary = new CriterionsSummary();
}
