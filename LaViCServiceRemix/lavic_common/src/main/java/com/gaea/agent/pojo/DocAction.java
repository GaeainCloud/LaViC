package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * DocAction
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("仿真模型的条令动作")
@JsonIgnoreProperties(ignoreUnknown = true)
public class DocAction {


    /**
     * 参见：装备Agent的代码分类：
     * LaViC体系仿真总体方案 *
     */
    @ApiModelProperty("装备Agent的代码分类 ")
    private List<String> handlingAgentFileters;


    /**
     * 选择逻辑的版本，当前1.0版本，暂时使用简单字符串实现各类选择逻辑功能
     */
    @ApiModelProperty("选择逻辑的版本")
    private String handlingAgentSelectorVer;

    /**
     * once 单次 执行成功一次后停止
     * period 周期 执行成功一次 周期执行
     */
    @ApiModelProperty("执行次数")
    private String repeatStatus = "period";


    /**
     * 动作选择器，例如：
     * 1.0版本下，RandomAvailableSelect表示在可用的SWT类型装备中随机选择一个
     */
    @ApiModelProperty("动作选择器")
    private List<String> handlingAgentSelector;

    /**
     * *动作关键字
     */
    @ApiModelProperty("动作关键字")
    private List<HandlingAgentAction> handlingAgentActions;

}
