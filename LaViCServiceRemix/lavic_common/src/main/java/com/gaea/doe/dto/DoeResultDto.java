package com.gaea.doe.dto;

import com.gaea.doe.pojo.VarSample;
import lombok.Data;

import java.util.List;

/**
 * The type Doe instance dto.
 */
@Data
public class DoeResultDto {


    /**
     * doe 实例指纹
     */
    private String doeResultSignature;

    /**
     *  关联实验设计配置指纹
     */
    private String attachedDoEConfigSig;

    /**
     *  参数采样
     */
    private List<VarSample> varSamples;
}
