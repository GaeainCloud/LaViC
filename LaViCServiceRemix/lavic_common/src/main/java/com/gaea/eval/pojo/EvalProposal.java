package com.gaea.eval.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;

import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;

@Data
@Document(collection = "EvalProposal") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("评估方案")
@JsonIgnoreProperties(ignoreUnknown = true)
@NoArgsConstructor
@AllArgsConstructor
public class EvalProposal {

    /**
     * 评估方案唯一标识
     */
    @ApiModelProperty("评估方案唯一标识")
    @Id
    private String evalSchemaSig = SnowflakeIdGenerator.getInstance().nextId();

    /**
     * 评估方案名称
     */
    @ApiModelProperty("评估方案名称")
    private String evalSchemaName;

    /**
     * 评估方案名称国际化
     */
    @ApiModelProperty("评估方案名称国际化")
    private String evalSchemaNameI18n;


    /**
     * 评估方案节点
     */
    @ApiModelProperty("评估方案节点")
    private List<EvalSchemaNode> evalSchemaNodes;

    /**
     * 评估方案数据源
     */
    @ApiModelProperty("评估方案数据源")
    private List<EvalSchemaDataSource> evalSchemaDataSources;

    /**
     * 数据处理结束节点（又称为阱节点）
     */
    @ApiModelProperty("数据处理结束节点（又称为阱节点）")
    private List<EvalSchemaDataSink> evalSchemaDataSinks;


    /**
     * 建改人和时间
     */
    @ApiModelProperty("建改人和时间")
    private Audit audit;

}
