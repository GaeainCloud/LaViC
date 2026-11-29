package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.fasterxml.jackson.databind.annotation.JsonDeserialize;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * Geometry
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("仿真模型任务路径")
@JsonIgnoreProperties(ignoreUnknown = true)
public class Geometry {

    /**
     * 坐标
     */
    @ApiModelProperty("坐标")
    @JsonDeserialize(using = GeometryCoordinatesDeserializer.class)
    private List<List<List<Double>>> coordinates;

    /**
     * 类型
     */
    @ApiModelProperty("类型")
    private String type;
}


