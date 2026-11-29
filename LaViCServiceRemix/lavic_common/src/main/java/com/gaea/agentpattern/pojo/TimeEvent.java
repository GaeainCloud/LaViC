package com.gaea.agentpattern.pojo;


import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Time event.
 *
 * @Author lrr
 * @Date 2024 /1/25 17:43
 */
@Data
@ApiModel("时间事件")
public class TimeEvent {


    /**
     * 基线事件类型
     */
    @ApiModelProperty("基线事件类型")
    private String baseEventType = "AbsoluteTimeOutEvent";

    /**
     * 时间事件ID
     */
    @ApiModelProperty("时间事件ID")
    private String timeEventId = "tmevi_"+ SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 时间事件名称
     */
    @ApiModelProperty("时间事件名称")
    private String timeEventName = "task_" + SnowflakeIdGenerator.getInstance().nextId().toString() ;

    /**
     * 时间起始时间点
     */
    @ApiModelProperty("时间起始时间点")
    private String timeEventStart = Long.toString(System.currentTimeMillis());

    /**
     * 时间结束时间点
     *  100s
     */
    @ApiModelProperty("时间结束时间点")
    private String timeEventEnd = Long.toString(System.currentTimeMillis() + 100 * 1000);

    /**
     * 时间事件的依赖事件ID
     */
    @ApiModelProperty("时间事件的依赖事件ID")
    private List<String> timeEventDependencies;

    /**
     * 时间事件携带信息
     */
    @ApiModelProperty("时间事件携带信息")
    private List<String> timeEventPayloads;

    /**
     * 计时结束后触发timeEventAssignee实例Agent中定义的某个动作
     */
    @ApiModelProperty("计时结束后触发timeEventAssignee实例Agent中定义的某个动作")
    private List<AxnTimeOut> axnsTimeOut;
}
