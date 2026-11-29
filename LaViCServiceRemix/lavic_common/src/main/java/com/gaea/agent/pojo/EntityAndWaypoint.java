package com.gaea.agent.pojo;

import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;

/**
 * The type Entity and waypoint.
 */
@Data
@Document(collection = "EntityAndWaypoint") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("Agent与航路点")
public class EntityAndWaypoint {
    /**
     * 航点id
     */
    @Id
    @ApiModelProperty("航点id 唯一标识")
    private String id;

    /**
     * 实体指纹
     */
    @ApiModelProperty("实体指纹")
    private long entityKey;

    /**
     * 传感器属性
     */
    @ApiModelProperty("传感器属性")
    private boolean sensorProperty;

    /**
     * 实体名称
     */
    @ApiModelProperty("实体名称")
    private String entityName;

    /**
     *  实体速度（米/秒）
     */
    @ApiModelProperty("实体速度（米/秒）")
    private double entitySpeed;

    /**
     * 实体运行时间（秒）
     */
    @ApiModelProperty("实体运行时间（秒）")
    private double entityRuntime;

    /**
     * 跟踪点列表
     */
    @ApiModelProperty("跟踪点列表")
    private List<List<Double>> trackingPoints;


    /**
     * 是否删除
     * @return
     */
    @ApiModelProperty("是否删除")
    private boolean isDel=false;


    
}
