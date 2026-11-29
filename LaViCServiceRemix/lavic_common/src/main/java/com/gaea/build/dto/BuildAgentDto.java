package com.gaea.build.dto;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.fasterxml.jackson.annotation.JsonProperty;
import com.gaea.build.Feature;
import com.gaea.build.Geometry;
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

import java.util.List;

@Data
@Document(collection = "BuildAgent") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("建筑")
@JsonIgnoreProperties(ignoreUnknown = true)
@NoArgsConstructor
@AllArgsConstructor
public class BuildAgentDto {
    /**
     * 想定ID
     */
    private String simulationSig;

    /**
     * 要素唯一标识
     */
    @Id
    private String buildAgentKey = "BuildAgent_" + SnowflakeIdGenerator.getInstance().nextId();

    /**
     * 初始位置范围
     */
    @ApiModelProperty("初始位置范围")
    private Geometry sourceGeometry;


    /**
     * 几何字段名称
     */
    @JsonProperty("name")
    private String name;

    /**
     * 缩略图
     */
    @ApiModelProperty("缩略图")
    private String thumbnail;



    /**
     * 建筑信息
     */
    @ApiModelProperty("建筑信息")
    private List<Feature> features;

    /**
     * 创建人、创建时间等信息
     */
    @ApiModelProperty("创建人、创建时间等信息")
    private Audit audit;
}


