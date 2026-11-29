package com.gaea.agent.dto;


import com.gaea.agent.pojo.BehaviorNode;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Behavior tree dto.
 */
@Data
@ApiModel("行为树DTO,用于对行为树进行编辑")
public class BehaviorTreeDto {

    /**
     * AgentKey
     */
    private String agentKey;

    /**
     * 行为树的key
     */
    @ApiModelProperty("行为树的key")
    private String btKey  = "" +  SnowflakeIdGenerator.getInstance().nextId().toString();


    /**
     * 行为树是否被激活
     */
    @ApiModelProperty("行为树是否被激活")
    private boolean btActivated  = false;

    /**
     * 行为树的名称
     */
    @ApiModelProperty("行为树的名称")
    private String btName;

    /**
     * 行为树的名称翻译
     */
    @ApiModelProperty("行为树的名称翻译")
    private String btNameI18n;

    /**
     * 行为树的根节点的Key
     */
    @ApiModelProperty("行为树的根节点的Key")
    private String btndRootKey;

    /**
     * 节点列表
     */
    @ApiModelProperty("节点列表")
    private List<BehaviorNode> btnds;
}
