package com.gaea.doe.dto;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * StopParam
 * <p>
 *
 * @author LRR
 * @since 2025/5/8
 */
@Data
public class StopParam {
    /**
     * doeId
     */
    @ApiModelProperty("实验设计配置Id,如果关闭DOE下所有,则此处必须传值！如果关闭单个则不需传。")
    private  String configId;

    /**
     * recordSig
     */
    @ApiModelProperty("实验记录唯一标识,如果如果关闭单个则必须需传,关闭DOE下所有则不需传")
    private String recordSig;

    /**
     * isStopAll
     */
    @ApiModelProperty("必添，是否关闭所有实验,true为关所有,false为关单个")
    private Boolean isStopAll;
}
