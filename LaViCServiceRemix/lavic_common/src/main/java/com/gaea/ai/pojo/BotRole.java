package com.gaea.ai.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * BotRole
 * <p>
 *
 * @author LRR
 * @since 2025/2/28
 */
@Data
public class BotRole {

    /**
     * 角色类型（只有两种）：
     * 机器人 Assistant
     * 用户 User
     */
    @ApiModelProperty("角色类型（只有两种）：机器人 Assistant 用户 User")
    private String roleType;


    /**
     * 角色对应的用户名:
     * 机器人的名称
     * 用户名
     */
    @ApiModelProperty("角色对应的用户名")
    private String roleName;
}
