package com.gaea.agent.dto;

import io.swagger.annotations.ApiModel;
import lombok.Data;

/**
 * The type Agent key plugin dto.
 */
@Data
@ApiModel("用于对仿真模型下的插件进行修改")
public class AgentKeyPluginDto {

    /**
     * AgentKey
     */
    private String agentKey;


    private String pluginSettings;

//    private String pathplannerKey;
//    private String pathplannerKeyword;
//    private String pathplannerName;
//    private String pathplannerNameI18n;
//    private String varDecoratorKey;
//    private String varDecoratorKeyword;
//    private String varDecoratorName;
//    private String varDecoratorNameI18n;
//    private String pluginName;
//    private String pluginNote;
//    private String pluginNoteI18n;
//    private String pluginSignature;
//    private Object pathplannerSettings; // Assuming this can be any type




}
