package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * BindAction
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("动作触发协议引擎")
@JsonIgnoreProperties(ignoreUnknown = true)
public class BindAction {


    /**
     * 动作触发协议引擎
     */
    @ApiModelProperty("动作触发协议引擎")
    private String actionTriggerFrameEngine = "";

    /**
     * 动作触发的协议帧msgkey
     * 当收到的协议帧msgkey符合要求就可以触发
     */
    @ApiModelProperty("动作触发的协议帧msgkey")
    private String actionTriggerMsgkey;

    /**
     *  动作触发条件
     *  当收到的协议帧msgkey符合条件
     */
    @ApiModelProperty("动作触发条件")
    private String actionTriggerCondition;

    /**
     * 动作关键字
     * Agent中定义个某个动作的关键字
     */
    @ApiModelProperty("动作关键字")
    public String actionKeyword;
}

