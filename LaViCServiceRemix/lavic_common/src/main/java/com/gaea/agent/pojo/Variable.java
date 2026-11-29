package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * Variable
 * 装备Agent在建模过程的那个中， 存在一些状态参数需要专门管理在Agent之内，
 * 用于记录装备Agent在运行过程中的一些状态变化，
 * 也是后续运行过程分析、日志分析、 行为触发和动力学切换判断等业务的关键数据结构。
 *
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("自定义参数配置")
@JsonIgnoreProperties(ignoreUnknown = true)
public class Variable {
    /**
     * 参数关键字
     */
    @ApiModelProperty("参数关键字")
    public String varKeyword = "";

    /**
     * 参数名称
     */
    @ApiModelProperty("参数名称")
    public String varName = "";

    /**
     *  参数签名
     */
    @ApiModelProperty("参数签名,唯一标识")
    private String varSig = "Var_"+ SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 参数英文名
     */
    @ApiModelProperty("参数英文名")
    public String varNameI18n  = "";


    /**
     * 参数名称翻译
     */
    @ApiModelProperty("参数名称翻译")
    public List<I18nLabel> i18nLabels;

    /**
     * 参数类型
     */
    @ApiModelProperty("参数类型")
    public String varType;

    /**
     * 标准变量编码
     * 一些变量不论变量名称叫啥，但是都可以统一在标准变量编码下具备同样的物理意义*
     */
    @ApiModelProperty("标准变量编码")
    public String stdCode;


    /**
     * 参数校验
     */
    @ApiModelProperty("参数校验")
    public VarDefSchema varSchema;

    /**
     * 参数默认值
     */
    @ApiModelProperty("参数默认值")
    public List<String> varDefault;

    /**
     * 界面访问标志位
     */
    @ApiModelProperty("界面访问标志位")
    public int access = 0;


    /**
     *修饰器插件名称
     */
    @ApiModelProperty("修饰器插件名称")
    private String varDecorator = "";

    /**
     * 修饰器插件配置JSON
     */
    @ApiModelProperty("修饰器插件配置JSON")
    private VarDecoratorSetting varDecoratorSettings;

    /**
     * 参数简码
     */
    @ApiModelProperty("参数简码")
    public int varIndexCode = 0;

    /**
     * 计量单位
     */
    @ApiModelProperty("计量单位")
    public String varUnit;
}

