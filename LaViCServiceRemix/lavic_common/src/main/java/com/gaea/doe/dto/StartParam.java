package com.gaea.doe.dto;


import lombok.Data;

/**
 * StartParam
 * 启动想定需要传递的参数
 *
 * @author LRR
 * @since 2025/5/8
 */
@Data
public class StartParam {

    /**
     * 想定Id
     */
    private String simulationId;

    /**
     * 实验设计配置id
     */
    private String configId;

    /**
     * 实验设计结果Id
     */
    private String doeResultSig;

    /**
     * 记录Id
     */
    private String recordId;

    /**
     * 启动方式
     * simulation： 启动想定
     * doe: 启动Doe
     * record: 启动记录
     */
    private String startType;
}
