package com.gaea.build;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;


/**
 * Geometry
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@JsonIgnoreProperties(ignoreUnknown = true)
public class Geometry {

    /**
     * 坐标
     */
    @ApiModelProperty("坐标")
    private Object coordinates;

    /**
     * 类型
     */
    @ApiModelProperty("类型")
    private String type;
}


