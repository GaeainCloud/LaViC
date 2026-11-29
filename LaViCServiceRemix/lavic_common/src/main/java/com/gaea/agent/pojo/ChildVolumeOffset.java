package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * ChildVolumeOffset
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("子实体偏移量")
@JsonIgnoreProperties(ignoreUnknown = true)
public class ChildVolumeOffset {

    /**
     * subagentKeyword
     */
    @ApiModelProperty("subagentKeyword")
    public String subagentKeyword;

    /**
     * 偏移量名称
     */
    @ApiModelProperty("偏移量名称")
    private String offsetName ="";

    /**
     * 偏移量名称英文
     */
    @ApiModelProperty("偏移量名称英文")
    private String offsetNameI18n ="";

    /**
     * 标定当前offset配置的key
     */
    @ApiModelProperty("标定当前offset配置的key")
    private String offsetKey  ="";

    /**
     * 某个子级agent的实体相对于agent笛卡尔坐标原点的x偏移量
     */
    @ApiModelProperty("某个子级agent的实体相对于agent笛卡尔坐标原点的x偏移量")
    private double offsetx0;

    /**
     * 某个子级agent的实体相对于agent笛卡尔坐标原点的y偏移量
     */
    @ApiModelProperty("某个子级agent的实体相对于agent笛卡尔坐标原点的y偏移量")
    private double offsety0;

    /**
     * 某个子级agent的实体相对于agent笛卡尔坐标原点的z偏移量
     */
    @ApiModelProperty("某个子级agent的实体相对于agent笛卡尔坐标原点的z偏移量")
    private double offsetz0;

    /**
     * 某个子级agent实体滚转轴偏转量
     */
    @ApiModelProperty("某个子级agent实体滚转轴偏转量")
    private double offsetroll0;

    /**
     * 某个子级agent实体俯仰轴偏转量
     */
    @ApiModelProperty("某个子级agent实体俯仰轴偏转量")
    private double offsetpitch0;

    /**
     * 某个子级agent实体方位轴偏转量
     */
    @ApiModelProperty("某个子级agent实体方位轴偏转量")
    private double offsetyaw0;

    /**
     * 保留一个一对多的外键
     */
    @ApiModelProperty("保留一个一对多的外键")
    private String[] movaxes;
}
