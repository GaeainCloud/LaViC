package com.gaea.user.pojo;

import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.UUID;

/**
 * The type Role.
 *
 * @Author lrr
 * @Date 2023 /6/28 13:04
 */
@Data
@Document(collection = "Role") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("Role")
@AllArgsConstructor
@NoArgsConstructor
public class Role {

    /**
     * id
     */
    @Id
    private String id= UUID.randomUUID().toString();

    /**
     * 角色名
     */
    private String name;

    /**
     * 是否为内置角色
     */
    @ApiModelProperty("是否为内置角色")
    private boolean isBuiltIn = false;
}
