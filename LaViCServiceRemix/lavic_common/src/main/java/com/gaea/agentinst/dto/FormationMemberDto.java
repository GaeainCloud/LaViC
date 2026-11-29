package com.gaea.agentinst.dto;

import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

/**
 * 便得以编成成员信息
 */
@Data
@NoArgsConstructor
@AllArgsConstructor
public class FormationMemberDto {

    /**
     * 想定Id
     */
    @ApiModelProperty("想定Id")
    private String scenarioId;

    /**
     * 编队编成Id
     */
    @ApiModelProperty("编队编成Id")
    private String formationSig;

    /**
     * 实例Id
     */
    @ApiModelProperty("实例Id")
    private String agentId;

    /**
     * agentName
     */
    @ApiModelProperty("agentName")
    private String agentName;


    /**
     * agent
     */
    @ApiModelProperty("实例别名")
    private String instanceName;

    /**
     * 编组偏移量x
     */
    @ApiModelProperty("编组偏移量x")
    private Double agentOffsetx;

    /**
     * 编组偏移量y
     */
    @ApiModelProperty("编组偏移量y")
    private Double agentOffsety;

    /**
     * 编组偏移量z
     */
    @ApiModelProperty("编组偏移量z")
    private Double agentOffsetz;

    /**
     * 是否是根节点
     */
    @ApiModelProperty("是否是根节点")
    private boolean isMainRoot;

    /**
     * 成员级别路径
     * 可以用于构建成员的建制编队编成关系，由列表中所有的isMainRoot=true节点的成员，作为树根节点，构建树
     * 根节点："<agentId1>"
     * 子节点: "<agentId1>/<agentId2>"
     */
    @ApiModelProperty("成员级别路径")
    private String memberLevelPath;

    /**
     * 成员索引
     * 成员索引在成员列表中不可重复，新建时可以自动生成
     */
    @ApiModelProperty("成员索引")
    private int memberIndex;
}
