package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.ArrayList;
import java.util.List;

/**
 * Action
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("Agent动作")
@JsonIgnoreProperties(ignoreUnknown = true)
public class Action {

    /**
     * axn的ID
     */
    @ApiModelProperty("动作ID")
    private String scriptId = "action_" + SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 动作关键字
     */
    @ApiModelProperty("动作关键字")
    public String axnKeyword ;

    /**
     * 动作名称（翻译名，首选中文）
     */
    @ApiModelProperty("动作名称")
    private String axnName;

    /**
     * 动作名称（翻译名，首选中文）
     */
    @ApiModelProperty("动作名称（国际化）")
    private String axnNameI18n ;

    /**
     * 国际化标签
     */
    @ApiModelProperty("国际化标签")
    private List<I18nLabel> i18nLabels = new ArrayList<I18nLabel>();

    /**
     *  动作图标（界面要呈现用小图标）
     */
    @ApiModelProperty("动作图标")
    private String axnIcon  ="";

    /**
     * 参数定义列表，这些参数会作为动作执行的外部输入参数
     */
    @ApiModelProperty("动作参数定义列表")
    private List<Variable> vardefs = new ArrayList<Variable>();

    /**
     *  动作执行脚本语言
     *  枚举类型
     * 0 - exprtk
     * 1 - lua
     * 2 - python*
     */
    @ApiModelProperty("动作执行脚本语言")
    private Integer scriptLang = 0;


    /**
     * 动作版本
     */
    @ApiModelProperty("动作版本")
    private Integer axnVersion = 0;

    /**
     *  Action是否已激活
     */
    @ApiModelProperty("Action是否已激活")
    private Boolean axnActivated  = false;


    /**
     * 动作执行计划
     */
    @ApiModelProperty("动作执行计划")
    private Integer axnRunningPlan = 0;


    /**
     * 动作执行是否为异步
     */
    @ApiModelProperty("动作执行是否为异步")
    private Boolean axnAsync = false;


    /**
     * 动作执行条件
     */
    @ApiModelProperty("动作执行条件")
    private List<String> axnRunningConds = new ArrayList<String>();



    /**
     * 动作执行脚本
     */
    @ApiModelProperty("动作执行脚本")
    private List<String> axnScript = new ArrayList<>();


    /**
     * 动作视图细节列表
     */
    @ApiModelProperty("动作视图细节列表")
    private List<AxnViewDetail> axnViewDetails = new ArrayList<>();


    /**
     * 自然语言脚本
     */
    @ApiModelProperty("自然语言脚本")
    private List<String> scriptTalk = new ArrayList<>();


    /**
     *
     * 动作OODA的类型
     * * */
    @ApiModelProperty("动作OODA的类型")
    private String actionTypeOODA;


    /**
     * 动作描述
     */
    @ApiModelProperty("动作描述")
    private String axnDesc;

    /**
     * 界面访问标志位
     */
    @ApiModelProperty("界面访问标志位")
    public int access = 0;
}

