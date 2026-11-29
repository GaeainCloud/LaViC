package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.ArrayList;
import java.util.List;

/**
 * Fldmd
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@NoArgsConstructor
@AllArgsConstructor
@ApiModel("仿真模型的场域")
@JsonIgnoreProperties(ignoreUnknown = true)
public class Fldmd {

    /**
     * 场域名称
     */
    @ApiModelProperty("场域名称")
    private String fldmdName =  "";

    /**
     * 场域名称英文
     */
    @ApiModelProperty("场域名称英文")
    private String fldmdNameI18n = "";

    /**
     * 国家化标签
     */
    @ApiModelProperty("国际化标签")
    private List<I18nLabel> i18nLabels = new ArrayList<I18nLabel>();


    /**
     * 场域关键字
     */
    @ApiModelProperty("场域关键字")
    public String fldmdkwd ="";

    /**
     * agent键
     */
    @ApiModelProperty("场域键")
    private String fldmdkey = "field_"+ SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 某个感知域的球心相对于agent笛卡尔坐标原点的x偏移量
     */
    @ApiModelProperty("某个感知域的球心相对于agent笛卡尔坐标原点的x偏移量")
    private Double offsetx = 0.0;

    /**
     * 某个感知域的球心相对于agent笛卡尔坐标原点的y偏移量
     */
    @ApiModelProperty("某个感知域的球心相对于agent笛卡尔坐标原点的y偏移量")
    private Double offsety  =  0.0;

    /**
     * 某个感知域的球心相对于agent笛卡尔坐标原点的z偏移量
     */
    @ApiModelProperty("某个感知域的球心相对于agent笛卡尔坐标原点的z偏移量")
    private Double offsetz   = 0.0;

    /**
     * 向上、水平、向下
     * -1 ：向下
     * 0 ： 水平
     * 1 ：向上
     * 2  ： 沿路径
     */
    @ApiModelProperty("向上、水平、向下")
    private int orient   = 0;


    /**
     *场域传感融合单元
     */
    @ApiModelProperty("场域传感融合单元")
    private String sensorFusionUnit ="";


    /**
     * 场域传感融合单元设置*
     */
    @ApiModelProperty("场域传感融合单元设置")
    private String sensorFusionUnitSettings = "";


    /**
     * 感知域
     */
    @ApiModelProperty("感知域")
    private List<Smd> smds;


    /**
     * 是否为被动场
     * 如果设定为被动场，遇到了外部主动场信号后会产生回波信号给到激发源*
     * */
    @ApiModelProperty("是否为被动场")
    private boolean passive  = false;


}
