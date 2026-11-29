package com.gaea.plugin.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.fasterxml.jackson.annotation.JsonIgnoreType;
import com.fasterxml.jackson.annotation.JsonProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.List;

/**
 * The type Plugin default setting.
 */
@Data
@NoArgsConstructor
@AllArgsConstructor
@JsonIgnoreProperties(ignoreUnknown = true)
public class PluginDefaultSetting {

    @JsonProperty("freqdistPlugin")
    private String freqdistPlugin;

    @JsonProperty("freqdistPluginSettings")
    private Object freqdistPluginSettings;

    @JsonProperty("dynSettings")
    private Object dynSettings;

    @JsonProperty("evidences")
    private List<Evidence> evidences;


    @JsonProperty("prejudgmentModels")
    private List<PrejudgmentModel> prejudgmentModels;

    @JsonProperty("paramsfilter")
    private  List<String> paramsfilter;


}
