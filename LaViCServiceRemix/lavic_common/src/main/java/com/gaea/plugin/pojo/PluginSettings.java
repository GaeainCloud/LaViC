package com.gaea.plugin.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.fasterxml.jackson.annotation.JsonIgnoreType;
import com.fasterxml.jackson.annotation.JsonInclude;
import com.fasterxml.jackson.annotation.JsonProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.List;

/**
 * The type Plugin settings.
 */
@Data
@JsonInclude(JsonInclude.Include.NON_NULL)
@NoArgsConstructor
@AllArgsConstructor
@JsonIgnoreProperties(ignoreUnknown = true)
public class PluginSettings {
    /**
     * Rcs 插件
     */
    @JsonProperty("pluginDefaultSettings")
    private PluginDefaultSetting pluginDefaultSettings;

    @JsonProperty("pluginDescription")
    private PluginDescription pluginDescription;

    @JsonProperty("pluginIndex")
    private int pluginIndex;

    @JsonProperty("pluginName")
    private String pluginName;

    @JsonProperty("pluginNote")
    private String pluginNote;

    @JsonProperty("pluginNoteI18n")
    private String pluginNoteI18n;

    @JsonProperty("pluginSignature")
    private String pluginSignature;

    @JsonProperty("pluginVariables")
    private List<PluginVariable> pluginVariables;


    /**
     * VarDecorator  Plugin
     */

    @JsonProperty("varDecoratorKey")
    private String varDecoratorKey;

    @JsonProperty("varDecoratorKeyword")
    private String varDecoratorKeyword;

    @JsonProperty("varDecoratorName")
    private String varDecoratorName;

    @JsonProperty("varDecoratorNameI18n")
    private String varDecoratorNameI18n;

    @JsonProperty("varDecoratorSettings")
    private Object varDecoratorSettings;



    /**
     * PathPlannerPlugun
     */
    @JsonProperty("pathplannerKey")
    private String pathplannerKey;

    @JsonProperty("pathplannerKeyword")
    private String pathplannerKeyword;

    @JsonProperty("pathplannerName")
    private String pathplannerName;

    @JsonProperty("pathplannerNameI18n")
    private String pathplannerNameI18n;

    @JsonProperty("pathplannerSettings")
    private Object pathplannerSettings;




    @JsonProperty("dynSettings")
    private Object dynSettings;

    @JsonProperty("modeSettings")
    private List<ModeSetting> modeSettings;


    @JsonProperty("rSchedulerKey")
    private String rSchedulerKey;

    @JsonProperty("rSchedulerKeyword")
    private String rSchedulerKeyword;

    @JsonProperty("rSchedulerName")
    private String rSchedulerName;

    @JsonProperty("rSchedulerNameI18n")
    private String rSchedulerNameI18n;

    @JsonProperty("rscType")
    private int rscType;

    @JsonProperty("ITU_Standard_Code")
    private String ITU_Standard_Code;




}