package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * Smd
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("感知域")
@JsonIgnoreProperties(ignoreUnknown = true)
public class Smd {

    /**
     * 初始工作模式
     *
     * InstFieldMediaWorkingMode_Sleep = -999,
     *     InstFieldMediaWorkingMode_Search = 0,
     *     InstFieldMediaWorkingMode_Tracking = 10,
     *     InstFieldMediaWorkingMode_LostProc = 20,
     *     InstFieldMediaWorkingMode_Reflect  = 30* *
     */
    @ApiModelProperty("初始工作模式")
    private int mode = 0;

    /**
     * 俯仰角
     */
    @ApiModelProperty("俯仰角")
    private Double pitch  = 0.0;


    /**
     * 方位角
     */
    @ApiModelProperty("方位角")
    private Double azimuth  = 0.0;

    /**
     *  某个场域俯仰张角（view angle, vangle）
     *  pitchvangle 范围 0-180°
     *  *
     */
    @ApiModelProperty("某个场域俯仰张角（view angle, vangle）")
    private Double dpch  = 0.0;

    /**
     * 某个场域方位张角（view angle, vangle）
     * azimuthvangle 范围 0-360°
     */
    @ApiModelProperty("某个场域方位张角（view angle, vangle）")
    private Double dazm  = 0.0;

    /**
     * 半径
     */
    @ApiModelProperty("半径")
    private Double radius = 0.0;

    /**
     * 增益图
     */
    @ApiModelProperty("增益图")
    private int gaingraph;


    /**
     * 保留值
     */
    @ApiModelProperty("保留值")
    private Double epsln  = 0.0;

    /**
     * 物理配置
     */
    @ApiModelProperty("物理配置")
    private int phyconf = 1 ;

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
    private int frqdist;

    /**
     * 频率分布设置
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
    private Double pwr_watts  = 670000.0;

    /**
     * 传播模型
     */
    @ApiModelProperty("传播模型")
    private int ppgt_mdl  = 0;


    /**
     *  场域id
     *  64位整数id
     */
    @ApiModelProperty("场域id")
    private String fldid;

    /**
     * 调制指纹id
     * * 64位整数
     */
    @ApiModelProperty("调制指纹id")
    private String modsig = new SnowflakeIdGenerator().nextId().toString();

    /**
     * 在多少毫秒时间内停止感知
     *  停止感知时间，如果某个感知域经历了stopSenseIn毫秒时长后，将会被回收或者转入LostProc工作模式
     */
    @ApiModelProperty("在多少毫秒时间内停止感知")
    private int stopSensingIn  = 0;

    /**
     *  当前感知域最大可以复制多少个
     *  感知域可以复制的最大数量*
     */
    @ApiModelProperty("当前感知域最大可以复制多少个")

    private int multiplier  = 0;

    /**
     * 感知域插件名称
     */
    private String sensorCorePlugin;


    /**
     * 感知域插件配置
     */
    private String sensorCorePluginSettings;



    /**
     * 感知域高度差模型
     */
    @ApiModelProperty("感知域高度差模型")
    private int wave_hgtdiff_model = 0;

    /**
     * 感知域高度差函数参数1
     */
    @ApiModelProperty("感知域高度差函数参数1")
    private int wave_hgtdiff_param1 = 0;

    /**
     * 感知域高度差函数参数2
     */
    @ApiModelProperty("感知域高度差函数参数2")
    private int wave_hgtdiff_param2 = 0;

}

