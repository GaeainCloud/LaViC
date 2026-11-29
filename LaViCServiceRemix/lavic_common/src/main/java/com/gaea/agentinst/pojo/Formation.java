package com.gaea.agentinst.pojo;


import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import org.springframework.data.annotation.Id;

import java.util.ArrayList;
import java.util.List;

/**
 * 编队编成
 */
@Data
@NoArgsConstructor
@AllArgsConstructor
@JsonIgnoreProperties(ignoreUnknown = true)
public class Formation {

    /**
     * 编队唯一指纹
     */
    @ApiModelProperty("编队唯一指纹")
    @Id
    private String formationSig = "formation_" + SnowflakeIdGenerator.getInstance().nextId();

    /**
     * 编队编码
     * 标识符，可以被Script引用的key
     */
    @ApiModelProperty("编队编码")
    private String formationCode;

    /**
     * 编队编成名称
     */
    @ApiModelProperty("编队编成名称")
    private String formationName;

    /**
     * 编队编成名称(中文)
     */
    @ApiModelProperty("编队编成名称(中文)")
    private String formationNameI18n;

    /**
     * 编队编成模式
     * - 长僚模式  0
     * - 对等模式  1
     */
    @ApiModelProperty("编队编成模式")
    private int formationPattern;

    /**
     * 编队编成参数
     */
    @ApiModelProperty("编队编成参数")
    private String formationPatternParams;

    /**
     * 编队成员列表
     */
    @ApiModelProperty("编队成员列表")
    private List<FormationMember> formationMembers = new ArrayList<>();
}
