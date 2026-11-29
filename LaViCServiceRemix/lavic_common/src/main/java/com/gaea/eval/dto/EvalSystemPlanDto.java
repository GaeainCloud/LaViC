package com.gaea.eval.dto;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import com.gaea.eval.pojo.ConsensusParam;
import com.gaea.eval.pojo.EvalIndexNode;
import com.gaea.eval.pojo.EvaluateEdge;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;

/**
 * The type Eval system.
 */
@Data
@Document(collection = "EvalSystemPlan") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("评估体系")
@JsonIgnoreProperties(ignoreUnknown = true)
@NoArgsConstructor
@AllArgsConstructor
public class EvalSystemPlanDto {

    /**
     * 体系唯一指纹
     */
    @ApiModelProperty("体系唯一指纹")
    @Id
    private String evalSysPlanSig = "evalsys_" + SnowflakeIdGenerator.getInstance().nextId();

    /**
     * 体系关键词
     */
    @ApiModelProperty("体系关键词")
    private String evalSysPlanKeyword;

    /**
     * 体系名称
     */
    @ApiModelProperty("体系名称")
    private String evalSysPlanName;

    /**
     * 体系名称国际化
     */
    @ApiModelProperty("体系名称国际化")
    private String evalSysPlanNameI18n;

    /**
     * 共识参数
     */
    @ApiModelProperty("共识参数")
    private List<ConsensusParam> consensusParams;

    /**
     * 体系引用指标
     */
    @ApiModelProperty("体系引用指标/节点")
    private List<EvalIndexNode> evaluateNodes;

    /**
     * 节点与节点之间的边
     */
    @ApiModelProperty("节点与节点之间的边")
    private List<EvaluateEdge> evaluateEdges;


}
