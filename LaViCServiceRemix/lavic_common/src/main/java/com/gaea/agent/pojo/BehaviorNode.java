package com.gaea.agent.pojo;


import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * BehaviorNode
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("行为树树节点")
@JsonIgnoreProperties(ignoreUnknown = true)
public class BehaviorNode {

    /**
     * 树节点Key
     */
    @ApiModelProperty("树节点Key")
    private String btndkey = SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 树节点名称
     */
    @ApiModelProperty("树节点名称")
    private String btndName;

    /**
     *  树节点名称翻译
     */
    @ApiModelProperty("树节点名称翻译")
    private String btndNameI18n;

    /**
     * 树节点父级路径
     */
    @ApiModelProperty("树节点父级路径")
    private String btndPath;

    /**
     * 描述节点类型
     * -1 - 未定义节点
     * 0 - 动作节点
     * 1 - 条件节点
     * 2 - 顺序节点
     * 3 - 选择节点
     * 4 - 组合逻辑节点
     */
    @ApiModelProperty("树节点类型")
    private int btndType = 0;

    /**
     * 脚本是否启用
     */
    @ApiModelProperty("脚本是否启用")
    private boolean btndScriptActivated = false;

    /**
     * 脚本代码内容
     */
    @ApiModelProperty("脚本代码内容")
    private List<String> btndScript;

    /**
     * 行为树动作
     */
    @ApiModelProperty("行为树动作")
    private List<BehaviorAction> btndAxns;
}

