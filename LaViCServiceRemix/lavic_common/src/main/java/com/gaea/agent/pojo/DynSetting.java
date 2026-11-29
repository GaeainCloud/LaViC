package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.fasterxml.jackson.annotation.JsonInclude;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.io.Serializable;

/**
 * DynSetting
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@JsonInclude(JsonInclude.Include.NON_NULL)
@NoArgsConstructor
@AllArgsConstructor
@ApiModel("仿真模型的动力学插件配置")
@JsonIgnoreProperties(ignoreUnknown = true)
public class DynSetting implements Serializable {
    /**
     * 插件名称
     */
    @ApiModelProperty("插件名称")
    private String pluginName;

    /**
     * 插件说明
     */
    @ApiModelProperty("插件说明")
    private String pluginNote;

    /**
     * 插件说明国际化(中文)
     */
    @ApiModelProperty("插件说明国际化(中文)")
    private String pluginNoteI18n;

    /**
     * 插件指纹
     */
    @ApiModelProperty("插件指纹")
    private String pluginSignature;

    /**
     * 插件默认配置
     */
    @ApiModelProperty("插件默认配置")
    @JsonIgnoreProperties(ignoreUnknown = true)
    private String pluginDefaultSettings;

}
