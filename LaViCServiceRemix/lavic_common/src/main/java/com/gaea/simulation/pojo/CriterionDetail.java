package com.gaea.simulation.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.ArrayList;
import java.util.List;

/**
 * 想定起始条件和终止条件详细设计
 */
@Data
@ApiModel("体系推演起始条件和终止条件详细设计")
@JsonIgnoreProperties(ignoreUnknown = true)
public class CriterionDetail {

    /**
     * 判据关键字，关键字必须要求字母数字下划线构成，字母开头*
     */
    @ApiModelProperty("判据关键字")
    private String criterionKeyword ="";

    /**
     * 判据针对的实例Agent的Id
     */
    @ApiModelProperty("判据针对的实例Agent的Id ")
    private String criterionAgentId = "";


    /**
     * agent装备分类标签
     */
    private String criterionAgentLabel;


    /**
     *  过滤类型
     */
    private String criterionAgentFileters = "";


    /**
     * 判据类型
     * AgentVarValue
     * AgentLocationStatus*
     */
    @ApiModelProperty("判据类型")
    private String criterionType ="";

    /**
     *参与判据计算的表达式中涉及到的参数值，
     * * 注意参数意义是根据criterionType来指定的，
     * * 例如AgentVarValue类型时，
     * * 参数表中的值都是AgentData参数池中的值，
     * * AgentLocationStatus类型时，
     * * 参数表中的值就是约定好的经度纬度高度的值
     */
    @ApiModelProperty("参与判据计算的表达式中涉及到的参数值")
    private List<String> criterionVariables = new ArrayList<String>();


    /**
     * 当前判据返回的表达式的值，返回值一定是一个布尔值(0是false，非0是true)
     */
    @ApiModelProperty("当前判据返回的表达式的值")
    private String criterionExpr = "";
}
