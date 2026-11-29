package com.gaea.rlconfig.pojo;

import com.fasterxml.jackson.annotation.JsonProperty;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * RlLogs
 * <p>
 * @author LRR
 * @since 2026/1/20
 */
@Data
public class RlLogs {

    /**
     * rlSig
     */
    @ApiModelProperty("rlConfigSig")
    private String rlConfigSig;


    /**
     * 想定ID
     */
    @ApiModelProperty("想定ID")
    private String simulationSig;


    /**
     * 实时日志
     */
    @ApiModelProperty("实时日志")
    private List<String> logs;

    /**
     * 训练进度
     */
    @ApiModelProperty("训练进度")
    private double progress;

    /**
     * 训练时长
     */
    @ApiModelProperty("训练时长/秒")
    private Long time;

    /**
     * 转化后的时长
     */
    @ApiModelProperty("转化后的时长")
    private String timeStr;


    /**
     * 可视化折线图
     */
    @ApiModelProperty("可视化折线图")
    private RlLoss loss;

    /**
     * 训练是否关闭
     */
    @ApiModelProperty("训练是否关闭")
    private boolean isStop = false;

}
