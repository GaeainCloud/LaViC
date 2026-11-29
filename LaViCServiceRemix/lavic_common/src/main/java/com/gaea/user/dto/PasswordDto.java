package com.gaea.user.dto;

import lombok.Data;

@Data
public class PasswordDto {

    /**
     * 旧密码
     */
    private String oldPassword;

    /**
     * 新密码
     */
    private String newPassword;
}
