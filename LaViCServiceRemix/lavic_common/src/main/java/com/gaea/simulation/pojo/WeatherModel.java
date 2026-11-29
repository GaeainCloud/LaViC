package com.gaea.simulation.pojo;

import com.gaea.agent.pojo.Waypoint;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * WeatherModel
 * <p>
 * @author LRR
 * @since 2026/1/27
 */
@Data
public class WeatherModel {
    /**
     * 气象模型Id
     */
    @ApiModelProperty("气象模型Id")
    private String weatherModelSig = SnowflakeIdGenerator.getInstance().nextId();

    /**
     * 气象模型类型
     */
    @ApiModelProperty("气象模型类型")
    private String weatherModelType;

    /**
     * 自定义参数
     */
    @ApiModelProperty("自定义参数")
    private List<WeatherModelVar> weatherModelVars;

    /**
     * 影响范围
     */
    @ApiModelProperty("影响范围")
    private List<List<Double>> waypoint;

}
