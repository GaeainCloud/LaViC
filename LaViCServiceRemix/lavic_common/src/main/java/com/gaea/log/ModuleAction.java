package com.gaea.log;

/**
 * ModuleAction
 * 表示对模块的所有操作类型
 *
 * @author LRR
 * @since 2025/3/28
 */
public enum ModuleAction {
    /**
     * 增加
     */
    CREATE("增加"),

    /**
     * 删除
     */
    DELETE("删除"),

    /**
     * 修改
     */
    UPDATE("修改"),

    /**
     * 查询
     */
    QUERY("查询"),

    /**
     * 导入
     */
    IMPORT("导入"),

    /**
     * 导出
     */
    EXPORT("导出"),

    /**
     * 登录
     */
    LOGIN("登入"),

    /**
     * 登录
     */
    WECHATLOGIN("微信登入"),

    /**
     * 退出
     */
    LOGOUT("登出"),

    /**
     * 其他自定义操作
     */
    CUSTOM("自定义");

    // 枚举字段，用于存储描述信息
    private final String description;

    // 构造方法，初始化描述信息
    ModuleAction(String description) {
        this.description = description;
    }

    // 提供一个方法来获取描述信息
    public String getDescription() {
        return description;
    }
}
