package com.gaea.log;

import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

/**
 * OperateUser
 * <p>
 *
 * @author LRR
 * @since 2025/3/28
 */
@Data
@AllArgsConstructor
@NoArgsConstructor
public class OperateUser {

    //用户id
    @ApiModelProperty("用户id")
    private String id;


    //用户账号
    @ApiModelProperty("用户账号")
    private String username;


    //用户名称
    @ApiModelProperty("用户名称")
    private String name;
}
