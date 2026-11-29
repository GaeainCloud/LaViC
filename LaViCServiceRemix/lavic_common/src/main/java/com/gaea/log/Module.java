package com.gaea.log;

/**
 * Module
 * LaViC中需要操作的所有的模块/对象
 *
 * @author LRR
 * @since 2025/3/28
 */
public enum Module {

    /**
     * 租户
     */
    Tenant("租户"),

    /**
     * 用户
     */
    USER("用户"),

    /**
     * 三维模型
     */
    MODEL("三维模型"),

    /**
     * 插件
     */
    PLUGIN("插件"),

    /**
     * 仿真模型
     */
    AGENT("仿真模型"),

    /**
     * 实例
     */
    AGENTINST("实例"),

    /**
     * 运行样式
     */
    AGENTRUNPATTERN("运行样式"),

    /**
     * 想定
     */
    SIMULATION("想定"),

    /**
     * DOE（设计实验）
     */
    DOE("DOE"),

    /**
     * 评估
     */
    EVALUATION("评估"),

    /**
     * AI助手
     */
    AI("AI助手");

    // 枚举字段，用于存储描述信息
    private final String description;

    // 构造方法，初始化描述信息
    Module(String description) {
        this.description = description;
    }

    // 提供一个方法来获取描述信息
    public String getDescription() {
        return description;
    }
}