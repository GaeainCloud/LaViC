package com.gaea.agent.pojo;


import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * SubAgent
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("子实体")
@JsonIgnoreProperties(ignoreUnknown = true)
public class SubAgent {
    /**
     * 组装关系key
     */
    @ApiModelProperty("组装关系key")
    private String asmKey = "asmkey_" + SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 组装关系名称
     */
    @ApiModelProperty("组装关系名称")
    private String asmName = "";

    /**
     * 组装关系名称翻译
     */
    @ApiModelProperty("组装关系名称翻译")
    private String asmNameI18n ="";

//    /**
//     *
//     */
//    private String parentPath;

    /**
     * 组装关系父级agent
     */
    @ApiModelProperty("组装关系父级agent")
    private String agentParent;

    /**
     * 组装关系子级agent
     */
    @ApiModelProperty("组装关系子级agent")
    private String agentChild;

    /**
     * 子项实例数量
     */
    @ApiModelProperty("子项实例数量")
    private Integer childVolume;

    /**
     * 子级实例数量数组
     */
    @ApiModelProperty("子级实例数量数组")
    public List<ChildVolumeOffset> childVolumeOffsets;

    /**
     * 是否可以分离
     */
    @ApiModelProperty("是否可以分离")
    private Boolean detachable = true;

    /**
     * 是否可以结合
     */
    @ApiModelProperty("是否可以结合")
    private Boolean attachable = true;

    /**
     * 是否是组装关系
     */
    @ApiModelProperty("是否是组装关系")
    private Boolean byAssembled = true;

}