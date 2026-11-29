package com.gaea.build;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

/**
 * Build
 * <p>
 *
 * @author LRR
 * @since 2026/1/29
 */
@Data
@JsonIgnoreProperties(ignoreUnknown = true)
@NoArgsConstructor
@AllArgsConstructor
public class Feature {

    /**
     * id
     */
    private String id;

    /**
     * 要素类型
     */
    @ApiModelProperty("要素类型")
    private String type = "Feature";

    /**
     * 几何体对象
     */
    @ApiModelProperty("几何体对象")
    private Geometry geometry;

    /**
     * 属性集合
     */
    @ApiModelProperty("属性集合")
    private BuildProperty properties;

}
