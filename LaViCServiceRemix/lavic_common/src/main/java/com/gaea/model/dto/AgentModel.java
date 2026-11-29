package com.gaea.model.dto;

import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import com.gaea.model.pojo.Description;
import com.gaea.model.pojo.ModelUrl;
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
 * AgentModel
 * <p>
 * @author LRR
 * @since 2025/6/17
 */
@Data
@Document(collection = "Model") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("三维模型文件对象")
@NoArgsConstructor
@AllArgsConstructor
public class AgentModel {


    /**
     * 仿真模型唯一Id
     */
    @ApiModelProperty("仿真模型唯一Id")
    private String agentKey;

    /**
     * 唯一指纹/id
     */
    @Id
    @ApiModelProperty("唯一指纹/id")
    private String sig = "asset_"+ SnowflakeIdGenerator.getInstance().nextId().toString();


    /**
     * 描述
     */
    @ApiModelProperty("描述")
    private Description description;


    /**
     * 模型名称
     */
    @ApiModelProperty("模型名称")
    private String modelName;

    /**
     * 小图标路径
     */
    @ApiModelProperty("小图标路径")
    private ModelUrl icon;

    /**
     * 缩略图路径
     */
    @ApiModelProperty("缩略图路径")
    private ModelUrl thumbnail;

    /**
     * 介绍
     */
    @ApiModelProperty("介绍")
    private String introduction;

    /**
     * 能力描述
     */
    @ApiModelProperty("能力描述")
    private String abilityDescription;

    /**
     * 地图图标类型
     * 暂时先修改为int  后续需要改为String
     */
    @ApiModelProperty("地图图标类型")
    private String mapIconType;

    /**
     * 地图图标路径
     */
    @ApiModelProperty("地图图标路径")
    private ModelUrl mapIconUrl;

    /**
     * 文件路径
     */
    @ApiModelProperty("三维模型文件路径")
    private List<ModelUrl> DimModelUrls;

    /**
     * pak路径
     */
    @ApiModelProperty("pak路径")
    private ModelUrl pakUrl;

    /**
     * 创建信息
     */
    @ApiModelProperty("创建信息")
    private Audit audit;

    /**
     * 是否删除
     */
    @ApiModelProperty("是否删除")
    private Boolean isDel = false;

}
