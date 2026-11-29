package com.gaea.ai.dto;

import com.fasterxml.jackson.annotation.JsonProperty;
import com.google.gson.annotations.SerializedName;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * ContentDto
 * <p>
 *
 * @author LRR
 * @since 2025/5/19
 */
@Data
public class ContentDto {

    /**
     * 输入的内容类型
     */
    @ApiModelProperty("输入的内容类型")
    private String type;

    /**
     * 文件内容
     */
    @JsonProperty("file_data")
    @SerializedName("file_data")
    private String fileContent;

    /**
     * 消息内容
     */
    @JsonProperty("text")
    private String text;


}
