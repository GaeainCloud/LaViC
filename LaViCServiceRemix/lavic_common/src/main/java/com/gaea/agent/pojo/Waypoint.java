package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * Waypoint
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("航路点")
@JsonIgnoreProperties(ignoreUnknown = true)
public class Waypoint {
    /**
     * 航路点实际列表，每一个航路点都是一个Array（包含5个元素）
     */
    @ApiModelProperty("航路点实际列表")
    private List<Double> wpsCore;

    /**
     * 是否使用扩展
     */
    @ApiModelProperty("是否使用扩展")
    private int useExt;

    /**
     * 速度
     */
    @ApiModelProperty("速度")
    private double speed;

    /**
     * 滚转
     */
    @ApiModelProperty("滚转")
    private double roll;

    /**
     * 俯仰
     */
    @ApiModelProperty("俯仰")
    private double pitch;

    /**
     * 偏航
     */
    @ApiModelProperty("偏航")
    private double yaw;

    /**
     * 偏航扩展
     */
    @ApiModelProperty("偏航扩展")
    private double yawEx;
}

