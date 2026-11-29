package com.gaea.eqc.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.mongodb.core.mapping.Document;

/**
 * The type Equip usage.
 */
@Data
@Document(collection = "EquipUsage") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("设备用途")
@JsonIgnoreProperties
public class EquipUsage {
    /**
     * 唯一指纹
     */
    @ApiModelProperty("唯一指纹")
    private String id;

    /**
     * 代码
     */
    @ApiModelProperty("代码")
    private String code;

    /**
     * 描述
     */
    @ApiModelProperty("描述")
    private String description;

    /**
     * 是否为内置
     */
    @ApiModelProperty("是否为内置")
    private boolean isBuiltIn = false;
}
