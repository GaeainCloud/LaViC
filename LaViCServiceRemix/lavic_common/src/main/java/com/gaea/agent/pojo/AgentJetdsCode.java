package com.gaea.agent.pojo;


import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * AgentJetdsCode
 * 使用JETDS联合电子类型命名系统，标注安装在实体上的装备。注意一个Agent上可能包含多个电子类型系统。
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("仿真模型的装备类型")
@JsonIgnoreProperties(ignoreUnknown = true)
public class AgentJetdsCode {

    /**
     * JETDS代码指纹
     */
    @ApiModelProperty("JETDS代码指纹")
    private String agentJetdsCodeSig  = "agntjetds_"+ SnowflakeIdGenerator.getInstance().nextId();


    /**
     * 当前Agent安装的一个JETDS代码，要符合标准要求。参看：
     * 从联合电子类型命名系统，看雷达系统功能
     * e.g. SPY 表示搜索雷达
     */
    @ApiModelProperty("当前Agent安装的一个JETDS代码，要符合标准要求。")
    private String agentJetdsCode;


    /**
     * JETDS代码扩展
     * e.g. 雷达型号 337
     */
    @ApiModelProperty("JETDS代码扩展")
    private String agentJetdsCodeEx;

    /**
     * 更新当前JETDS代码关联的动作，用于存储actionKeyword，可以去axns列表中选择这个关键字
     */
    @ApiModelProperty("更新当前JETDS代码关联的动作")
    private String[] relatedActions;
}

