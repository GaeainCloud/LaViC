package com.gaea.eval.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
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

/**
 * 共识参数
 */
@Data
@Document(collection = "ConsensusParam") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("共识参数")
@JsonIgnoreProperties(ignoreUnknown = true)
@NoArgsConstructor
@AllArgsConstructor
public class ConsensusParam {

    /**
     * 共识参数键
     */
    @Id
    @ApiModelProperty("共识参数键")
    private String consensusParamSig = "csp_"+ SnowflakeIdGenerator.getInstance().nextId();

    /**
     * 共识参数关键字
     */
    @ApiModelProperty("共识参数关键字")
    private String consensusParamKeyword;

    /**
     * 共识参数名称
     */
    @ApiModelProperty("共识参数名称")
    private String consensusParamName;

    /**
     * 共识参数国际化
     */
    @ApiModelProperty("共识参数国际化")
    private String consensusParamNameI18n;

    /**
     * 共识参数类型
     */
    @ApiModelProperty("共识参数类型")
    private String consensusParamType;


    /**
     * 共识参数默认值
     */
    @ApiModelProperty("共识参数默认值")
    private List<String> consensusParamDefault;


    /**
     * 共识参数单位
     */
    @ApiModelProperty("共识参数单位")
    private String consensusParamUnit;


}
