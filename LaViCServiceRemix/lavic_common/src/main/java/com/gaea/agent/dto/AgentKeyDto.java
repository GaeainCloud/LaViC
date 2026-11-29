package com.gaea.agent.dto;

import io.swagger.annotations.ApiModel;
import lombok.AllArgsConstructor;
import lombok.Data;

import java.util.Set;

/**
 * The type Agent key dto.
 *
 * @Author lrr
 * @Date 2024 /1/28 20:13
 */
@Data
@AllArgsConstructor
@ApiModel("仿真模型KeyDTO,用于根据仿真模型Key或者样式id进行操作")
public class AgentKeyDto {

    private  Set<String> agentKey;

    private String patternKey;
}
