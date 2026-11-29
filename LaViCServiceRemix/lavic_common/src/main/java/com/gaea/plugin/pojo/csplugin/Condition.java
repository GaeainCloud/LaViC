package com.gaea.plugin.pojo.csplugin;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * The type Condition.
 *
 * @Author lrr
 * @Date 2023 /3/10 23:41
 */
@Data
public class Condition {

    /**
     * payload选出参数名称
     */
    @ApiModelProperty("payload选出参数名称")
    private String paramName;

    /**
     * payload选出激发枚举
     */
    @ApiModelProperty("payload选出激发枚举")
    private String triggerEnum;
}
