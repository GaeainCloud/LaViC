package com.gaea.agent.pojo;


import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * Fence
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("仿真模型中的约束围栏配置")
@JsonIgnoreProperties(ignoreUnknown = true)
public class Fence {

    /**
     * 约束围栏键
     */
    @ApiModelProperty("约束围栏键")
    private String fenceKey = "fence_"+ SnowflakeIdGenerator.getInstance().nextId().toString();


    /**
     * 约束围栏关键字
     */
    @ApiModelProperty("约束围栏关键字")
    public String fenceKeyword  = "";

    /**
     * 约束围栏坐标系
     */
    @ApiModelProperty("约束围栏坐标系")
    private int fenceFrame  = 0 ;

    /**
     * 一系列点位，三个值double值表达
     */
    @ApiModelProperty("一系列点位，三个值double值表达")
    private List<Object> fencePoints;

    /**
     * 约束围栏名称英文
     */
    @ApiModelProperty("约束围栏名称英文")
    private String fenceName =  "";

    /**
     * 约束围栏名称中文
     */
    @ApiModelProperty("约束围栏名称中文")
    private String fenceNameI18n = "";
}
