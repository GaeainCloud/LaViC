package com.gaea.agent.dto;


import com.gaea.agent.pojo.PoiGeoJson;
import com.gaea.agent.pojo.Variable;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Poi dto.
 *
 * @Author lrr
 * @Date 2023 /11/20 17:51
 */
@Data
public class PoiDto {
    /**
     * AgentKey
     */
    private String agentKey;

    /**
     * 兴趣点键
     */
    private String poiKey = "poi_" + SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 兴趣点关键字
     */
    private String poiKeyword;

    /**
     * 坐标系
     */
    private int poiFrame;

    /**
     * poi标签
     */
    private List<String> poiLabels;

    /**
     * 镶嵌在POI上的方向
     */
    private int poiDirection;

    /**
     * 一个点位，三个值double值表达
     */
    private List<Object> poiPoint;

    /**
     * 以POI为标识点的一个几何
     */
    private PoiGeoJson poiGeoJSON;


    /**
     * 兴趣点显示名英文
     */
    private String poiName;

    /**
     * 兴趣点显示名中文
     */
    private String poiNameI18n;

    /**
     * 兴趣点绑定参数列表
     */
    /**
     * 兴趣点绑定参数列表
     */
    @ApiModelProperty("兴趣点绑定参数列表")
    private  List<Variable> poiVarDefs;
}
