package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * AxnViewDetail
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("动作视图细节")
@JsonIgnoreProperties(ignoreUnknown = true)
public class AxnViewDetail {

    /**
     * 动作视图名称
     */
    @ApiModelProperty("动作视图名称")
    private String axnViewName = "";

    /**
     * 动作视图关键字
     */
    @ApiModelProperty("动作视图关键字")
    public String axnViewKeyword = "";

}
