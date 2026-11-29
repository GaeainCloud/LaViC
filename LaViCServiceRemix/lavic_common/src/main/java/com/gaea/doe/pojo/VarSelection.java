package com.gaea.doe.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Var selection.
 */
@Data
public class VarSelection {
    /**
     * 实例id
     */
    @ApiModelProperty("实例id")
    private String agentId;

    /**
     * 输入参数选择
     */
    @ApiModelProperty("输入参数选择")
    private List<InputVarSelection> inputVarSelections;

    /**
     * 输出参数选择
     */
    @ApiModelProperty("输出参数选择")
    private List<OutputVarSelection> outputVarSelections;

}
