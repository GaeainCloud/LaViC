package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.ArrayList;
import java.util.List;

/**
 * OODA
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("仿真模型中配置的OODA")
@JsonIgnoreProperties(ignoreUnknown = true)
public class OODA {
    /**
     * ooda唯一标识
     */
    @ApiModelProperty("ooda唯一标识")
    private String scriptId = "ooda_" + SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * ooda名称
     */
    @ApiModelProperty("ooda名称")
    private String oodaName;

    /**
     * 国际化ooda名称
     */
    @ApiModelProperty("国际化ooda名称")
    private String oodaNameI18n = "";

    /**
     * 定义OODA逻辑的语言
     *   枚举类型
     * 0 - exprtk
     * 1 - lua
     * 2 - python
     */
    @ApiModelProperty("定义OODA逻辑的语言")
    private int scriptLang =0;

    /**
     * 当前代码解析器的版本
     */
    @ApiModelProperty("当前代码解析器的版本")
    private int oodaVersion = 0;

    /**
     * OODA是否激活
     */
    @ApiModelProperty("OODA是否激活")
    private Boolean oodaActivated  = false;

    /**
     * 先通过普通用途进行过滤，如果不满足Usage的过滤条件就先不执行下面的过滤逻辑，如果满足，则继续判断oodaFilter的逻辑
     */
    @ApiModelProperty("先通过普通用途进行过滤，如果不满足Usage的过滤条件就先不执行下面的过滤逻辑，如果满足，则继续判断oodaFilter的逻辑")
    private int oodaUsageFilter = 0;

    /**
     * vardefschema
     * 如果使用exprtk语言，脚本函数实施文档参见*
     */
    @ApiModelProperty("vardefschema")
    private List<String> oodaScript =new ArrayList<>();


    /**
     * 行为OODA自然语言描述
     * 专门用来描述一下上脚本的实施逻辑，这个描述会对自然语言引擎融合现有LaViC配置脚本有很大的帮助
     */
    @ApiModelProperty("行为OODA自然语言描述")
    private List<Object> scriptTalk =new ArrayList<>();

    /**
     * ooda描述
     */
    @ApiModelProperty("ooda描述")
    private String oodaDesc;
}