package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.UUID;

/**
 * I18nLabel
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@AllArgsConstructor
@NoArgsConstructor
@ApiModel("国际化标签")
@JsonIgnoreProperties(ignoreUnknown = true)
public class I18nLabel {

    /**
     * 唯一标识
     */
    @ApiModelProperty("唯一标识")
    private String uuid = UUID.randomUUID().toString();

    /**
     * 需要翻译的字段
     */
    @ApiModelProperty("需要翻译的字段")
    private String transtgt = "";
}
