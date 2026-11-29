package com.gaea.user.pojo;

import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.awt.*;
import java.util.List;


/**
 * The type Tenant.
 */
@Data
@Document(collection = "Tenant") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("系统角色")
@AllArgsConstructor
@NoArgsConstructor
public class Tenant {
    /**
     * 租户号，是000001这种的
     * 需要保持唯一
     */
    @Id
    @ApiModelProperty("租户Id/租户号")
    private String tenantId;

    /**
     * 租户名称
     */
    @ApiModelProperty("租户名称")
    private String tenantName;
    

    /**
     * GeoJson访问路径
     */
    @ApiModelProperty("GeoJson访问路径")
    private List<String> geoJsonUrl;

    /**
     * 图标状态
     */
    @ApiModelProperty("图标状态")
    private boolean iconStatus = false;

    /**
     * 参与方状态
     * 是否启用参与方
     */
    @ApiModelProperty("参与方状态")
    private boolean campStatus = false;

    /**
     * 系统名称
     */
    @ApiModelProperty("系统名称")
    private String systemName;

    /**
     * 首页图片链接
     */
    @ApiModelProperty("首页图片")
    private String homePagePic;


    /**
     * 是否启用当前租户，至多选一个为true，
     * true 启用
     * false 禁用
     */
    @ApiModelProperty("是否启用")
    private boolean isEnable = false;

    /**
     * * gitLab用户组Id
     */
    @ApiModelProperty("gitLab用户组Id")
    private String gitLabGroupId;

    /**
     * * gitLab的用户组token
     */
    @ApiModelProperty("gitLab token")
    private String gitLabToken;


    /**
     * 该租户下的DOE最大运行数量
     */
    @ApiModelProperty("DOE最大运行数量")
    private Integer doeMaxRunNum = 1;

    /**
     * 是否为内置租户
     */
    @ApiModelProperty("是否为内置租户")
    private boolean isBuiltIn = false;

    /**
     * 状态
     * false : 未删除（可用）
     * true : 已删除
     */
    @ApiModelProperty("状态")
    private boolean delete = false;


}
