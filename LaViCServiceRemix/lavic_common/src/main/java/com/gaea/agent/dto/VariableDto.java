package com.gaea.agent.dto;


import com.gaea.agent.pojo.I18nLabel;
import com.gaea.agent.pojo.VarDecoratorSetting;
import com.gaea.agent.pojo.VarDefSchema;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Variable dto.
 *
 * @Author lrr
 * @Date 2023 /10/9 10:15
 */
@Data
public class VariableDto {

    /**
     *  代理id
     */
    private String  agentKey;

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
