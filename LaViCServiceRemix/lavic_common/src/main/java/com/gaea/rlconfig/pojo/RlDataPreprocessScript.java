package com.gaea.rlconfig.pojo;

import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * RlDataPreprocessScript
 * <p>
 * @author LRR
 * @since 2026/1/20
 */
@Data
public class RlDataPreprocessScript {
    /**
     * 脚本Id
     */
    @ApiModelProperty("脚本Id")
    private String scriptSig  = SnowflakeIdGenerator.getInstance().nextId();

    /**
     * 脚本名称
     */
    @ApiModelProperty("脚本名称")
    private String scriptName;

    /**
     * 脚本内容
     */
    @ApiModelProperty("脚本内容")
    private List<String> script;
}
