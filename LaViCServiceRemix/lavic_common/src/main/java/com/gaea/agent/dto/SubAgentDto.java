package com.gaea.agent.dto;
import com.gaea.agent.pojo.ChildVolumeOffset;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import lombok.Data;

import java.util.List;

/**
 * The type Sub agent dto.
 *
 * @Author lrr
 * @Date 2024 /1/11 10:35
 */
@Data
public class SubAgentDto {

    /**
     * AgentKey
     */
    private String agentKey;

    /**
     * 组装关系key
     */
    private String asmKey  = "asmkey_"+ SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 组装关系名称
     */
    private String asmName;

    /**
     * 组装关系名称翻译
     */
    private String asmNameI18n;

    /**
     *
     */
    private String parentPath;

    /**
     * 组装关系父级agent
     */
    private String agentParent;

    /**
     * 组装关系子级agent
     */
    private String agentChild;

    /**
     * 子项实例数量
     */
    private Integer childVolume;

    /**
     *  子级实例数量数组
     */
    private List<ChildVolumeOffset> childVolumeOffsets;

    /**
     * 是否可以分离
     */
    private Boolean detachable;

    /**
     * 是否可以结合
     */
    private Boolean attachable;

    /**
     * 是否是组装关系
     */
    private Boolean byAssembled;


}
