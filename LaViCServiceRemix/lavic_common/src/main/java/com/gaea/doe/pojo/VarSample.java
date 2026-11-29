package com.gaea.doe.pojo;

import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.ArrayList;
import java.util.List;

/**
 * The type Var sample.
 */
@Data
public class VarSample {

    /**
     *参数采样指纹
     */
    @ApiModelProperty("参数采样指纹")
    private String varSampleSig = "varsmpl_"+ SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     *参数选择指纹
     */
    @ApiModelProperty("参数选择指纹")
    private String varSelectionSig = "";

    /**
     * 参数采样值
     */
    @ApiModelProperty("参数采样值")
    private List<String> varSampleValue =new ArrayList<>();
}
