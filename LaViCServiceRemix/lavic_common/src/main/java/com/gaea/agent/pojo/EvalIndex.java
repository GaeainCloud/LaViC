package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.List;

/**
 * The type Eval index.
 */
@Data
@AllArgsConstructor
@NoArgsConstructor
@ApiModel("仿真模型中的评估指标")
@JsonIgnoreProperties(ignoreUnknown = true)
public class EvalIndex {

    /**
     * 评估指标指纹
     */
    @ApiModelProperty("评估指标指纹")
    private String evalIndexSig = SnowflakeIdGenerator.getInstance().nextId();

    /**
     * 评估指标名称
     */
    @ApiModelProperty("评估指标名称")
    private String evalIndexName;


    /**
     * 评估指标名称中文
     */
    @ApiModelProperty("评估指标名称中文")
    private String evalIndexNameI18n;

    /**
     * 评估指标关键字
     */
    @ApiModelProperty("评估指标关键字")
    private String evalIndexKeyword;

    /**
     * 评估指标标签
     * 注意可以有多个指标参与计算，同时这些指标是通过中后台的评估指标体系定义后，构造的的指标标签体系
     * "WS/Radar/MaxDetectDist"
     */
    @ApiModelProperty("评估指标标签")
    private List<String> evalIndexLabels;

    /**
     * 评估指标单位
     */
    @ApiModelProperty("评估指标单位")
    private String evalIndexUnit;

    /**
     * 评估指标需求值
     * 会根据指标类型来转换成目标值，参与评估指标的计算
     */
    @ApiModelProperty("评估指标需求值")
    private String evalIndexExpectedValue;

    /**
     * 评估指标类型
     * 与参数定义的参数类型一致，但是要独立的数据结构存储
     */
    @ApiModelProperty("评估指标类型")
    private String evalIndexType;

    /**
     * 评估指标计算脚本
     * 一个独立的评估指标计算脚本，可以访问到当前Agent下的所有自定义参数，可以通过脚本方式计算得到评估指标
     */
    @ApiModelProperty("评估指标计算脚本")
    private List<String> evalIndexScripts;

    /**
     * 评估指标自然语言描述
     */
    @ApiModelProperty("评估指标自然语言描述")
    private List<String> evalIndexTalks;
}
