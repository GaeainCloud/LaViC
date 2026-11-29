package com.gaea.rlconfig.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * RlActionVar
 * <p>
 * @author LRR
 * @since 2026/1/20
 */
@Data
public class RlActionVar {
    /**
     * 动作关键字
     */
    @ApiModelProperty("动作关键字")
    private String axnKeyword;

    /**
     * 动作参数
     */
    @ApiModelProperty("动作参数")
    private List<String> axnVars;
}
