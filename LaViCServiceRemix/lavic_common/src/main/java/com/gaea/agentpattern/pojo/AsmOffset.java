package com.gaea.agentpattern.pojo;

import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * The type Asm offset.
 *
 * @Author lrr
 * @Date 2024 /2/1 18:54
 */
@Data
@ApiModel("Agent下子实体的偏移量")
public class AsmOffset {
    /**
     * 某个子级agent的实体相对于agent笛卡尔坐标原点的x偏移量
     */
    @ApiModelProperty("某个子级agent的实体相对于agent笛卡尔坐标原点的x偏移量")
    private double offsetx0 = 0.0;

    /**
     * 某个子级agent的实体相对于agent笛卡尔坐标原点的y偏移量
     */
    @ApiModelProperty("某个子级agent的实体相对于agent笛卡尔坐标原点的y偏移量")
    private double offsety0 = 0.0;

    /**
     * 某个子级agent的实体相对于agent笛卡尔坐标原点的z偏移量
     */
    @ApiModelProperty("某个子级agent的实体相对于agent笛卡尔坐标原点的z偏移量")
    private double offsetz0 = 0.0;

    /**
     * 某个子级agent实体滚转轴偏转量
     */
    @ApiModelProperty("某个子级agent实体滚转轴偏转量")
    private double offsetroll0 = 0.0;

    /**
     * 某个子级agent实体俯仰轴偏转量
     */
    @ApiModelProperty("某个子级agent实体俯仰轴偏转量")
    private double offsetpitch0 = 0.0;

    /**
     * 某个子级agent实体方位轴偏转量
     */
    @ApiModelProperty("某个子级agent实体方位轴偏转量")
    private double offsetyaw0 = 0.0;
}
