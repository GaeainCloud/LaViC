package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.fasterxml.jackson.annotation.JsonProperty;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * StopCond
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("停止条件数据")
@JsonIgnoreProperties(ignoreUnknown = true)
public class StopCond {

    /**
     * 停止类型
     * 枚举值
     * 0，航路最终点抵达后停止
     * 1, 附着到其他实体后停止
     * 2, 爆炸停止*
     */
    @ApiModelProperty("停止类型，0-航路最终点抵达后停止，1-附着到其他实体后停止，2-爆炸停止")
    @JsonProperty("stopCondType")
    private int stopCondType = 0;

    /**
     * 进近距离
     */
    @ApiModelProperty("进近距离")
    @JsonProperty("vicinityDist")
    private Number vicinityDist = 0;


    /**
     * 循环次数
     * 航路循环条件：
     * 当航路最后一个点位置跟航线的第一个航点的距离，小于vicinityDist距离后，可以实现航路的循环执行
     * -1 ： 无限循环
     *  0 ： 不循环执行航路
     *  1 ： 循环执行航路一次
     *  2 ： 循环执行航路两次
     */
    @ApiModelProperty("循环次数")
    @JsonProperty("loopTimes")
    private int loopTimes =0;


    /**
     * 是否停止推演
     */
    @ApiModelProperty("是否停止推演")
    @JsonProperty("isStopped")
    private boolean isStopped = false;
}
