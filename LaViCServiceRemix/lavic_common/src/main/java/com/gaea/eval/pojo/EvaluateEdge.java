package com.gaea.eval.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

/**
 * EvaluateEdge
 * <p>
 *
 * @author LRR
 * @since 2025/3/18
 */
@Data
@Document(collection = "EvaluateEdge") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("评估指标之间的边")
@JsonIgnoreProperties(ignoreUnknown = true)
@NoArgsConstructor
@AllArgsConstructor
public class EvaluateEdge {

    /**
     * 边的标识
     */
    @ApiModelProperty("边的标识")
    @Id
    private String edgeSig;

    @ApiModelProperty("起始节点的标识")
    private String evalIdxSysSigFrom;


    @ApiModelProperty("终止节点的标识")
    private String evalIdxSysSigTo;


    @ApiModelProperty("边的权重")
    private Double edgeWeight;

    /**
     * 指标所在的体系指纹
     */
    @ApiModelProperty("边所在的体系指纹")
    private String parentEvalSysSig;
}
