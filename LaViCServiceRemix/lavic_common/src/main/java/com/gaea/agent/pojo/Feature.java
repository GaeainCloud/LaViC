package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * Feature
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("仿真模型中的GeoJson中的几何数据")
@JsonIgnoreProperties(ignoreUnknown = true)
public class Feature {

    /**
     * 存储该特征要素的实际形状描述
     */
    @ApiModelProperty("存储该特征要素的实际形状描述")
    private Geometry geometry;

    /**
     * 存储该要素的属性
     */
    @ApiModelProperty("存储该要素的属性")
    private Object properties;

    /**
     * 存储要素类型（Point(点),LineString,Polygon,MultiPoint(多点),MultiLineString(多线)和
     */
    @ApiModelProperty("存储要素类型（Point(点),LineString,Polygon,MultiPoint(多点),MultiLineString(多线)和MultiPolygon(多面)")
    private String type;
}
