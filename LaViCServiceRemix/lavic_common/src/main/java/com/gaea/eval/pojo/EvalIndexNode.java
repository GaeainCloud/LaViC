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
 * The type Eval index system.
 */
@Data
@Document(collection = "EvalIndexNode") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("评估指标/评估体系的节点")
@JsonIgnoreProperties(ignoreUnknown = true)
@NoArgsConstructor
@AllArgsConstructor
public class EvalIndexNode {

    /**
     * 评估指标唯一指纹
     */
    @ApiModelProperty("评估指标唯一指纹")
    @Id
    private String evalIdxSysSig = "evalidxsys_"+ SnowflakeIdGenerator.getInstance().nextId();

    /**
     * 评估指标关键字
     */
    @ApiModelProperty("评估指标关键字")
    private String evalIdxSysKeyword;

    /**
     * 评估指标名称英文
     */
    @ApiModelProperty("评估指标名称")
    private String evalIdxSysName;

    /**
     * 评估指标名称中文
     */
    @ApiModelProperty("评估指标名称中文")
    private String evalIdxSysNameI18n;

    /**
     * 评估指标类型
     */
    @ApiModelProperty("评估指标类型")
    private String evalIdxSysType;

    /**
     * 评估指标默认值
     */
    @ApiModelProperty("评估指标默认值")
    private List<String> evalIdxSysDefault;

    /**
     * 评估指标单位
     */
    @ApiModelProperty("评估指标单位")
    private String evalIdxSysUnit;

    /**
     * 评估指标约束Schema
     */
    @ApiModelProperty("评估指标约束Schema")
    private Object evalIdxSysSchema;

    /**
     * 界面访问标志位
     */
    @ApiModelProperty("界面访问标志位")
    private int evalIdxSysAccess;

    /**
     * 父级指标路径
     */
    @ApiModelProperty("父级指标路径")
    private String evalIdxSysParentPath;


    /**
     * 指标所在的体系指纹
     */
    @ApiModelProperty("指标所在的体系指纹")
    private String parentEvalSysSig;


    /**
     * 节点类型
     * 0: 根节点
     * 1: 分支节点
     * 2: 叶子节点
     */
    @ApiModelProperty("节点类型")
    private int evalIdxSysBranchType;

    /**
     * 脚本
     */
    @ApiModelProperty("脚本")
    private List<String> evalIdxSysScript;

    /**
     * 共识参数指纹
     */
    @ApiModelProperty("共识参数指纹")
    private String consensusParamSig;
}
