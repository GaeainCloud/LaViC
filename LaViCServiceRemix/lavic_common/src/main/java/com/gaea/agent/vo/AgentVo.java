package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.fasterxml.jackson.annotation.JsonProperty;
import com.fasterxml.jackson.annotation.JsonPropertyOrder;
import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import com.gaea.agent.pojo.EvalIndex;
import com.gaea.model.pojo.Model;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Set;

/**
 * Agent
 * Agent是后台通用的配置功能，内部包含一个装备的基础特性数据，
 * 类比于装备的通用平台，例如Tesla车辆通用平台，
 * 具备了一辆特斯拉汽车的绝大多数的系统功能，但是在成为交付生产的商品车之前，
 * 需要在选配单上勾选一些配置项才能成为一辆具体的车；
 * 装备实体类比于增加一个配置项基本已经可以形成一个装备实体了，
 * 例如已经在Tesla平台上勾选了一些配置项，并将这个配置项存储起来形成一个型号例如Model 3，
 * 此时就对应一个装备实体，可以认为装备实体是装备Agent加上配置项构造的结果；
 * 进而在体系仿真中，只有赋予一个装备实体Agent一个实例化的操作，
 * 令其成为一个具体的实例装备，具备一个独一无二的车架号或者序列号，
 * 这个实例才能参与到正式的体系仿真推演中。此时一个实体Agent实例化后就变成了实例Agent。
 *
 * 装备Agent的通用配置主要面向一些顶层的配置项设置，这些数据主要用于标识当前Agent的数据库中唯一性和在运行样式中的唯一性。
 * 需要指出：Agent类型主要分为两种：装备Agent和场景Agent，
 * 二者的数据结构是共用的，而区分二者的字段就是这个Agent类型字符串。当AgentType是"Instagent" - 表示装备Agent；"Scene" - "表示场景Agent"。
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
public class AgentVo {

    /**
     * agent键
     * agentkey_12345abcde
     */
    @Id
    @ApiModelProperty("Agent唯一标识")
    private String agentKey = "AGENTKEY_" + SnowflakeIdGenerator.getInstance().nextId().toString();


    /**
     * Agent描述
     */
    @ApiModelProperty("Agent描述")
    private String agentDesc;

    /**
     * Agent核心功能
     */
    @ApiModelProperty("Agent核心功能")
    private String agentCoreFunc;

    /**
     * Agent常见搭配
     */
    @ApiModelProperty("Agent常见搭配")
    private List<AgentCommonlyUsed> agentCommonlyUsed;

    /**
     * 使用方法介绍
     */
    @ApiModelProperty("使用方法介绍")
    private String agentUsage;

    /**
     * 视频功能展示
     */
    @ApiModelProperty("视频功能展示")
    private String agentVideoUrl;

    /**
     * 相关想定案例
     */
    @ApiModelProperty("相关想定案例")
    private List<RelatedSimulation> relatedSimulation;



    /**
     * agent名称
     */
    @ApiModelProperty("agent名称")
    private String agentName = "";


    /**
     * 国际化Agent名称
     * 注意此国际化的名称，可以支持加载其他的多国语言包，用于快速仿真推演*
     */
    @ApiModelProperty("国际化Agent名称")
    private String agentNameI18n = "";


    /**
     * 动作数组
     */
    @ApiModelProperty("动作数组")
    public List<Action> axns = new ArrayList<>();


    /**
     * OODA数组
     */
    @ApiModelProperty("OODA数组")
    private List<OODA> oodas = new ArrayList<>();



    /**
     * 建改人员建改时间
     */
    @ApiModelProperty("建改人员建改时间")
    private Audit audit;



}