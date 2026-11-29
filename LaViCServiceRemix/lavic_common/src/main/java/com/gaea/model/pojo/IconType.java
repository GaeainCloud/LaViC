package com.gaea.model.pojo;


import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

/**
 * The type Icon type.
 */
@Data
@Document(collection = "IconType") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("军标类型")
@AllArgsConstructor
@NoArgsConstructor
public class IconType {
    /**
     * 图标类型唯一指纹
     * 后边需要改为String
     * 暂时定死只有三种
     * 0 - GaeaSeries
     * 1 - MIL-STD-2525, US Military Symbols
     * 2 - GJB-XXXXX 所描述的军用图标
     */
    @Id
    @ApiModelProperty("图标类型唯一指纹")
    private String id  = SnowflakeIdGenerator.getInstance().nextId().toString();
    /**
     * 图标类型名称
     */
    @ApiModelProperty("图标类型名称")
    private String iconType;

    /**
     * 是否为内置
     */
    @ApiModelProperty("是否为内置")
    private boolean isBuiltIn = false;
}
