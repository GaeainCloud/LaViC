package com.gaea.agent.dto;

import com.gaea.agent.pojo.DocAction;
import com.gaea.agent.pojo.DoctRangeCondition;
import com.gaea.agent.pojo.I18nObject;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Doctrine dto.
 */
@Data
public class DoctrineDto {
    @ApiModelProperty("agentKey")
    private String agentKey;

    /**
     * 实例id*
     */
    @ApiModelProperty("实例id")
    private String agentId;

    /**
     * 条令关键字
     */
    @ApiModelProperty("条令关键字")
    public String doctKeyword;

    /**
     *  条令名称
     */
    @ApiModelProperty("条令名称")
    private String doctName;

    /**
     * 条令名称国际化
     */
    @ApiModelProperty("条令名称国际化")
    private String doctNameI18n;

    /**
     * 国际化数据库
     */
    @ApiModelProperty("国际化数据库")
    private I18nObject i18n;

    /**
     * 条令指纹
     */
    @ApiModelProperty("条令指纹")
    private String doctSignature = "doctsig_" + SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 条令所属Agent实例
     */
    @ApiModelProperty("条令所属Agent实例")
    private String doctOwnerAgentId;

    /**
     * 条令动作列表
     */
    @ApiModelProperty("条令动作列表")
    private List<DocAction> doctActions;


    /**
     * 目标识别电磁特征识别插件
     */
    @ApiModelProperty("")
    private List<String> doctTargetCgntvEMSigFeats;


    /**
     * 目标识别机械波特征识别插件
     */
    @ApiModelProperty("目标识别机械波特征识别插件")
    private List<String> doctTargetCgntvSWSigFeats;

    /**
     * 目标识别IFF敌我识别
     */
    private List<String> doctTargetCgntvIFFs;

    /**
     * 条令时间条件
     */
    private List<String> doctTimeCondition;

    /**
     * 条令距离条件
     */
    @ApiModelProperty("条令距离条件")
    private DoctRangeCondition doctRangeCondition;
}
