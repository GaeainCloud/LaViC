package com.gaea.agent.dto;

import lombok.Data;

import java.util.Date;

/**
 * The type Intelligence param.
 *
 * @Author lrr
 * @Date 2023 /4/7 14:42
 */
@Data
public class IntelligenceParam {
    /**
     * 开始时间
     */
    private Date createdTime;

    /**
     * 结束时间
     */
    private Date stopTime;

    /**
     * 经度
     */
    private Double longitude;

    /**
     * 纬度
     */
    private Double latitude;

    /**
     * 高度
     */
    private Double altitude;

    /**
     * 滚转角度
     */
    private Double roll;

    /**
     * 俯仰角度
     */
    private Double pitch;

    /**
     * 偏航角度
     */
    private Double yaw;

    /**
     * ip
     */
    private String ip;

    /**
     * 端口
     */
    private Integer port;

    /**
     * 文本
     */
    private String text;

}
