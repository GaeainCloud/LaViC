package com.gaea.simulation.dto;

import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.ArrayList;
import java.util.List;

/**
 * 想定起始条件和终止条件详细设计
 */
@Data
public class CriterionDetailDto {

    /**
     * 体系推演指纹
     */
    @ApiModelProperty("体系推演指纹")
    private String simulationSig = "";

    /**
     * 实验设计指纹
     */
    @ApiModelProperty("实验设计指纹")
    private String doeConfigSig = "";

    /**
     * 判据关键字，关键字必须要求字母数字下划线构成，字母开头*
     */
    @ApiModelProperty("判据关键字")
    private String criterionKeyword = "criterion"+ SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 判据针对的实例Agent的Id
     */
    @ApiModelProperty("判据针对的实例Agent的Id ")
    private String criterionAgentId ="";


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
    private List<String> criterionVariables = new ArrayList<>();


    /**
     * 当前判据返回的表达式的值，返回值一定是一个布尔值(0是false，非0是true)
     */
    @ApiModelProperty("当前判据返回的表达式的值")
    private String criterionExpr ="";

}
