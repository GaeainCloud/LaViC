package com.gaea.plugin.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.agent.pojo.*;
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

import java.util.ArrayList;
import java.util.List;

/**
 * 感知组件
 * <p>
 *
 * @Description: TODO
 * @author：LRR
 * @date：2025/2/6
 */
@Data
@Document(collection = "SmdComponent") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("感知组件")
@JsonIgnoreProperties(ignoreUnknown = true)
@NoArgsConstructor
@AllArgsConstructor
public class SmdComponent {
    /**
     * agent键
     * agentkey_12345abcde
     */
    @Id
    @ApiModelProperty("Agent唯一标识")
    private String agentKey = "AGENTKEY_" + SnowflakeIdGenerator.getInstance().nextId().toString();


    /**
     * Agent描述
     */
    @ApiModelProperty("Agent描述")
    private String agentDesc = "";


    /**
     * agent名称
     */
    @ApiModelProperty("agent名称")
    private String agentName = "";

    /**
     * 国际化Agent名称
     * 注意此国际化的名称，可以支持加载其他的多国语言包，用于快速仿真推演*
     */
    @ApiModelProperty("国际化Agent名称")
    private String agentNameI18n = "";

    /**
     *
     */
    @ApiModelProperty("agent路径")
    private String agentPath = "";

    /**
     * 此标识符名称只能是字母数字下划线组成，字母开头的标识符
     * 正例：keyword, k_123456
     * 反例：1_xx, _xxx, &*(abc
     */
    @ApiModelProperty("标识符名称")
    private List<I18nLabel> i18nLabels = new ArrayList<>();

    /**
     * 标识符名称
     */
    @ApiModelProperty("标识符名称")
    public String agentKeyword = "";

    /**
     * agent标签
     */
    @ApiModelProperty("agent标签")
    private List<String> agentUsageLabel = new ArrayList<>();


    /**
     * 瘦模型（低模）精简示意作用
     */
    @ApiModelProperty("瘦的模型路径,存网页模型路径")
    private String modelUrlSlim = "";

    /**
     * `
     * 胖模型（高模）视景展示作用
     */
    @ApiModelProperty("胖的模型路径,pak存储路径")
    private String modelUrlFat = "";

    /**
     * 中等的模型路径
     */
    @ApiModelProperty("中等的模型路径")
    private String modelUrlMedium = "";

    /**
     * pak路径
     */
    @ApiModelProperty("pak路径")
    private String modelUrlPAK = "";

    /**
     * 模型URL标识
     */
    @ApiModelProperty("模型路径符号")
    private List<ModelUrlSymbol> modelUrlSymbols = new ArrayList<>();

    /**
     * 抽象模型（离散化模型）用于实体占位区域场计算使用
     */
    @ApiModelProperty("抽象模型（离散化模型）用于实体占位区域场计算使用")
    private List<ModelAbstract> modelAbstracted = new ArrayList<>();


    /**
     * Agent类型
     */
    @ApiModelProperty("Agent类型")
    private String agentType = "";


    /**
     * 感知域数组
     */
    @ApiModelProperty("感知域数组")
    public List<Fldmd> fldmds = new ArrayList<>();



    /**
     * 参数定义数组
     */
    @ApiModelProperty("参数定义数组")
    public List<Variable> vardefs = new ArrayList<>();


    /**
     * 变量池数组
     */
    @ApiModelProperty("变量池数组")
    private List<VarPool> varpool = new ArrayList<>();

    /**
     * OODA数组
     */
    @ApiModelProperty("OODA数组")
    private List<OODA> oodas = new ArrayList<>();


    /**
     * 建改人员建改时间
     */
    @ApiModelProperty("建改人员建改时间")
    private Audit audit;

}
