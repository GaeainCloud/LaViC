package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.ArrayList;
import java.util.List;

/**
 * Poi
 * 兴趣点  POI是一种交换信息格式，POI的数据来源往往不在当前的实例Agent的配置数据中，
 * 而是有赖于运行时从其他的数据来源（通常是场景实例Agent中）提取后设定到当前的实例Agent中。
 * 运行时POI会与约束围栏联合使用，用于刷新当前实例Agent所需要的运行路径。
 * 注意POI点要跟实体Agent的中心一起参与Gaeactor的索引碰撞检测。
 * 对于装备Agent而言，一些装备上离散的位置点，在业务扩展上是有丰富意义的。
 * 兴趣点中包含的GeoJSON，也将会被装备Agent或场景Agent提取出来构造成用于计算实体占位的离散空间单元。
 *
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("仿真模型中的兴趣点")
@JsonIgnoreProperties(ignoreUnknown = true)
public class Poi {

    /**
     * 兴趣点键
     */
    @ApiModelProperty("兴趣点键")
    private String poiKey = "poi_" + SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 兴趣点关键字
     */
    @ApiModelProperty("兴趣点关键字")
    public String poiKeyword ="";

    /**
     * 坐标系
     */
    @ApiModelProperty("坐标系")
    private int poiFrame = 0;

    /**
     * poi标签
     */
    @ApiModelProperty("poi标签")
    private List<String> poiLabels = new ArrayList<String>();

    /**
     * 镶嵌在POI上的方向
     */
    @ApiModelProperty("镶嵌在POI上的方向")
    private int poiDirection  = 0;

    /**
     * 一个点位，三个值double值表达
     */
    @ApiModelProperty("一个点位，三个值double值表达")
    private List<Object> poiPoint;

    /**
     * 以POI为标识点的一个几何
     */
    @ApiModelProperty("以POI为标识点的一个几何")
    private PoiGeoJson poiGeoJSON;

    /**
     * 兴趣点显示名英文
     */
    @ApiModelProperty("兴趣点显示名英文")
    private String poiName = "";

    /**
     * 兴趣点显示名中文
     */
    @ApiModelProperty("兴趣点显示名中文")
    private String poiNameI18n = "";

    /**
     * 兴趣点绑定参数列表
     */
    @ApiModelProperty("兴趣点绑定参数列表")
    private  List<Variable> poiVarDefs;

    /**
     * 自然语言描述
     */
    @ApiModelProperty("自然语言描述")
    private List<String> poiTalk;
}
