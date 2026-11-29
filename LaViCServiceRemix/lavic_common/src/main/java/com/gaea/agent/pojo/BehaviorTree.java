package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;

/**
 * BehaviorTree
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@Document(collection = "BehaviorTree") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("行为树")
@JsonIgnoreProperties(ignoreUnknown = true)
public class BehaviorTree {

    /**
     * 行为树是否被激活
     */
    @ApiModelProperty("行为树是否被激活")
    private boolean btActivated  = false;

    /**
     * 行为树的key
     */
    @ApiModelProperty("行为树的key")
    private String btKey = SnowflakeIdGenerator.getInstance().nextId().toString();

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
