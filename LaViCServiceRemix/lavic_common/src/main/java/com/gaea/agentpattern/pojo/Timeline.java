package com.gaea.agentpattern.pojo;


import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Timeline.
 *
 * @Author lrr
 * @Date 2024 /1/25 17:42
 */
@Data
@ApiModel("时间线")
public class Timeline {
    /**
     * agentId
     */
    @ApiModelProperty("agentId  实例id")
    private String timeEventAgentId = SnowflakeIdGenerator.getInstance().nextId().toString();


    /**
     * 时间事件携带的Agent的信息
     */
    @ApiModelProperty("时间事件携带的Agent的信息")
    private Object timeEventAgentInfo;

    /**
     * 时间事件定义
     */
    @ApiModelProperty("时间事件定义")
    private List<TimeEvent> timeEvents;
}
