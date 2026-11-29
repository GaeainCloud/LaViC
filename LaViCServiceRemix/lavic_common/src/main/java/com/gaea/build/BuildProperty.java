package com.gaea.build;

import com.fasterxml.jackson.annotation.JsonProperty;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * BuildProperty
 * <p>
 * @author LRR
 * @since 2026/1/29
 */
@Data
public class BuildProperty {

    /**
     *  OGC 要素 ID
     */
    @ApiModelProperty("OGC 要素 ID")
    @JsonProperty("ogc_fid")
    private String ogcFid;

    /**
     * 数据来源
     */
    @ApiModelProperty("数据来源")
    private Object sources;

    /**
     * 原始Id
     */
    @ApiModelProperty("原始Id")
    private String id;

    /**
     * 建筑物高度
     */
    @ApiModelProperty("建筑物高度")
    private Double height;

    /**
     * 模型名称
     */
    @ApiModelProperty("模型名称")
    private String name;


    /**
     * 变化参数/方差
     */
    @ApiModelProperty("变化参数/方差")
    private String var;

    /**
     * 所属地区
     */
    @ApiModelProperty("所属地区")
    private String region;

    @ApiModelProperty("num_floors")
    @JsonProperty("num_floors")
    private int numFloors;
}
