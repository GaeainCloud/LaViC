package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.fasterxml.jackson.annotation.JsonInclude;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * Physics
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@JsonInclude(JsonInclude.Include.NON_NULL)
@ApiModel("仿真模型中通信协议下的物理配置")
@JsonIgnoreProperties(ignoreUnknown = true)
public class Physics {
    /**
     * 电磁波属性
     * 枚举值：非电磁波、γ射线、X射线、紫外线、可见光、红外线、微波、工业电波
     */
    @ApiModelProperty("电磁波属性")
    private Double emgwpty  = 0.0;

    /**
     * 声波属性
     * 枚举值，非声波，次声波、可听声波、超声波
     */
    @ApiModelProperty("声波属性")
    private Double sndwpty  = 0.0;

    /**
     * 频率均值
     */
    @ApiModelProperty("频率均值")
    private Double frqmean  = 0.0;

    /**
     * 频率均值
     */
    @ApiModelProperty("频率均值")
    private Double frqvarn  = 0.0;

    /**
     * 频率分布
     * 枚举值，正态分布和均匀分布
     */
    @ApiModelProperty("频率分布")
    private int frqdist  = 0;

    /**
     *  频率分布设置
     */
    @ApiModelProperty("频率分布设置")
    private String frqdistcfg;

    /**
     * 波动量级
     * 枚举值, Hz，kHz，MHz，GHz，THz，PHz
     */
    @ApiModelProperty("波动量级")
    private Double wavescale  = 0.0;

    /**
     * 波动用途
     */
    @ApiModelProperty("波动用途")
    private int frqusage  = 0;

    /**
     * 波动收发特性
     */
    @ApiModelProperty("波动收发特性")
    private int wavesndrcv  = 0;

    /**
     * 静默间隙
     */
    @ApiModelProperty("静默间隙")
    private Double silencegap  = 0.0;

    /**
     * 功率
     */
    @ApiModelProperty("功率")
    private Double pwr_watts  = 0.0;

    /**
     * 传播模型
     */
    @ApiModelProperty("传播模型")
    private int ppgt_mdl  = 0;
}

