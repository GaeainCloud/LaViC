package com.gaea.agent.pojo;


import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * HandlingAgentAction
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("仿真模型的动作关键字信息")
@JsonIgnoreProperties(ignoreUnknown = true)
public class HandlingAgentAction {

    /**
     * 动作指纹
     */
    @ApiModelProperty("动作指纹")
    private String haaSig = "haa_" + SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 动作主体，可以是一些变量
     * - $$Self 表示当前条令所在的Agent Id，例如阿利伯克
     * - $$SelectedAgentId 表示当前RandomAvailableSelect计算选择返回的可以被指派的实例Agent Id，例如标准III
     */
    @ApiModelProperty("动作主体，可以是一些变量")
    private String subject;

    /**
     * 表示当前动作的关键字，要符合标识符明明规则
     */
    @ApiModelProperty("表示当前动作的关键字，要符合标识符命名规则")
    private String keyword;

    /**
     * *触发时间的偏移量
     */
    @ApiModelProperty("触发时间的偏移量")
    private int timeOffset;

    /**
     * 输入参数
     */
    @ApiModelProperty("输入参数")
    private String inputVar;
}

