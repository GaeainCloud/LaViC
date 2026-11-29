package com.gaea.user.pojo;

import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;

/**
 * The type System role.
 */
@Data
@Document(collection = "SystemRole") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("系统角色")
public class SystemRole {

    /**
     * 系统角色id
     */
    @ApiModelProperty(value = "系统角色id")
    @Id
    private String systemRoleId= SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 系统角色名
     */
    @ApiModelProperty(value = "系统角色名")
    private String system;

    /**
     * 系统角色可访问的系统
     */
    @ApiModelProperty(value = "系统角色可访问的系统")
    private List<String> systemAccess;
}
