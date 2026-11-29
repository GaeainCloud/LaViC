package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.ArrayList;
import java.util.List;

/**
 * ModelAbstract
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("抽象模型（离散化模型）用于实体占位区域场计算使用")
@JsonIgnoreProperties(ignoreUnknown = true)
public class ModelAbstract {

    /**
     * 抽象模型轮廓参考关键字
     */
    @ApiModelProperty("抽象模型轮廓参考关键字")
    public String abstProfileKeyword = "";


    /**
     * 抽象模型投影轮廓参考
     * 经纬度 0
     * 笛卡尔 1
     * 二维
     */
    @ApiModelProperty("抽象模型投影轮廓参考")
    private int abstProfileFrame = 0;

    /**
     * 投影分辨率
     */
    @ApiModelProperty("投影分辨率")
    private int abstProfileResolution = 0;

    /**
     * 投影点经纬
     */
    @ApiModelProperty("投影点经纬")
    private List<Object> abstProfileLonLat = new ArrayList<>();


    /**
     * 抽象模型轮廓（笛卡尔轮廓）
     */
    @ApiModelProperty("抽象模型轮廓（笛卡尔轮廓）")
    private List<Object> abstProfileCarteXY = new ArrayList<>();

    /**
     * 抽象模型轮廓对应占位高度索引列表，列表大小与abstProfileLonLat或abstProfileCarteXY大小一致
     */
    @ApiModelProperty("抽象模型轮廓对应占位高度索引列表")
    private List<Double> abstHeights = new ArrayList<>();


    /**
     * 抽象模型轮廓对应占位高度索引分辨率
     */
    @ApiModelProperty("抽象模型轮廓对应占位高度索引分辨率")
    private int abstHeightResolution = 0;


}

