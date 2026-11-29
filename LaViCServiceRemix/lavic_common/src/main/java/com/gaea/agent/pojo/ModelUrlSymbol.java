package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * ModelUrlSymbol
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("模型URL标识")
@JsonIgnoreProperties(ignoreUnknown = true)
public class ModelUrlSymbol {

    /**
     * 二维标识系列名称
     */
    @ApiModelProperty("二维标识系列名称")
    private int symbolSeries = 1;

    /**
     * 二维标识系列下具体表示描述名
     */
    @ApiModelProperty("二维标识系列下具体表示描述名，军标链接")
    private String symbolName = "";

    /**
     * 缩略图路径
     */
    @ApiModelProperty("二维标识缩略图路径")
    private String thumbnail;

}
