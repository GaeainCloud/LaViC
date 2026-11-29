package com.gaea.cmo.pojo;


import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.TimeUtil;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * The type Audit.
 *
 * @Author lrr
 * @Date 2023 /2/9 14:27 五个审计/查询条件
 */
@Data
@ApiModel("创建人、创建时间、修改人、修改时间、是否删除")
@JsonIgnoreProperties(ignoreUnknown = true)
public class Audit {
    /**
     * 素材创建人ID
     */
    @ApiModelProperty("创建人Id")
    public String createdById;

    /**
     * 素材创建人
     */
    @ApiModelProperty("创建人")
    public String createdBy;
    /**
     * 素材创建时间
     */
    @ApiModelProperty("创建时间")
    public String createdOn = TimeUtil.getCurrentTime();

    /**
     * 素材修改时间
     */
    @ApiModelProperty("修改时间")
    public String updatedOn = TimeUtil.getCurrentTime();

    /**
     * 素材修改人
     */
    @ApiModelProperty("修改人")
    public String updatedBy;

    /**
     * 素材修改人
     */
    @ApiModelProperty("修改人Id")
    public String updatedById;


    /**
     * 启动时间
     */
    @ApiModelProperty("启动时间")
    public String startTime = TimeUtil.getCurrentTime();

    /**
     * 启动人
     */
    @ApiModelProperty("启动人")
    public String startBy;


    /**
     * 素材修改人
     */
    @ApiModelProperty("启动人Id")
    public String startById;


    /**
     * 结束时间
     */
    @ApiModelProperty("启动时间")
    public String stopTime;

    /**
     * 结束人
     */
    @ApiModelProperty("启动人")
    public String stopBy;


    /**
     * 结束人Id
     */
    @ApiModelProperty("启动人Id")
    public String stopById;

    /**
     * token
     */
    @ApiModelProperty("token")
    private String token;
}
