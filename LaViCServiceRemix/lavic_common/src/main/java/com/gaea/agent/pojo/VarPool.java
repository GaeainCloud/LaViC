package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.ArrayList;
import java.util.List;

/**
 * VarPool
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("参数池")
@NoArgsConstructor
@JsonIgnoreProperties(ignoreUnknown = true)
public class VarPool {
    /**
     * 唯一标识
     */
    @ApiModelProperty("唯一标识")
    private String varSig ="";

    /**
     * 参数数据
     */
    @ApiModelProperty("参数数据")
    private List<String> varData = new ArrayList<String>();

    /**
     * Instantiates a new Var pool.
     *
     * @param varSig  the var sig
     * @param varData the var data
     */
    public VarPool(String varSig, List<String> varData) {
        this.varSig = varSig;
        this.varData = varData;
    }
}

