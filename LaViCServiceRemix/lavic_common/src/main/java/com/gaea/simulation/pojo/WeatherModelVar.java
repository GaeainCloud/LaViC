package com.gaea.simulation.pojo;

import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * WeatherModelVar
 * <p>
 * @author LRR
 * @since 2026/1/27
 */
@Data
public class WeatherModelVar {
    /**
     * 参数Id
     */
    @ApiModelProperty("参数Id")
    private String modelVarSig = SnowflakeIdGenerator.getInstance().nextId();

    /**
     * 参数名
     */
    @ApiModelProperty("参数名")
    private String name;

    /**
     * 参数取值范围
     */
    @ApiModelProperty("参数取值范围")
    private String range;

    /**
     * 参数值
     */
    @ApiModelProperty("参数值")
    private String value;

    /**
     * 单位
     */
    @ApiModelProperty("单位")
    private String unit;

}
