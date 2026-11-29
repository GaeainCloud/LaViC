package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.fasterxml.jackson.annotation.JsonInclude;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.ArrayList;
import java.util.List;

/**
 * PoiGeoJson
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@JsonInclude(JsonInclude.Include.NON_NULL)
@ApiModel("仿真模型的兴趣点路径")
@JsonIgnoreProperties(ignoreUnknown = true)
public class PoiGeoJson {
    /**
     *   特征（Feature）或者特征集合
     */
    @ApiModelProperty("特征（Feature）或者特征集合")
    private List<Feature> features = new ArrayList<Feature>();

    /**
     * 类型
     */
    @ApiModelProperty("类型")
    private String type;
}
