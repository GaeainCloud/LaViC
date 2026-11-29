package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * BehaviorAction
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("行为树的动作")
@JsonIgnoreProperties(ignoreUnknown = true)
public class BehaviorAction {


    /**
     *  行为动作的key
     */
    @ApiModelProperty("行为树动作的key")
    private String btndAxnKey;

    /**
     * 行为树动作输入对象
     */
    @ApiModelProperty("行为树动作输入对象")
    private String btndAxnInputObject;
}
