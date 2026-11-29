package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.ArrayList;
import java.util.List;

/**
 * CognitiveConfig
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("仿真模型的装备类型")
@JsonIgnoreProperties(ignoreUnknown = true)
public class CognitiveConfig {


    /**
     * 插件列表
     */
    @ApiModelProperty("插件列表")
    public List<CognitivePlugin> plugins = new ArrayList<>();
}
