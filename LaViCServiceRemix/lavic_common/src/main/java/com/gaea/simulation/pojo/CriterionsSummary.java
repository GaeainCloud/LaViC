package com.gaea.simulation.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * The type Criterions summary.
 */
@Data
@ApiModel("体系推演退出判据列表结果汇总表达式")
@JsonIgnoreProperties(ignoreUnknown = true)
public class CriterionsSummary {
    /**
     * 想定退出判据列表结果汇总表达式，返回布尔值
     */
    @ApiModelProperty("想定退出判据列表结果汇总表达式，返回布尔值")
    private String criterionSummaryExpr = "";
}
