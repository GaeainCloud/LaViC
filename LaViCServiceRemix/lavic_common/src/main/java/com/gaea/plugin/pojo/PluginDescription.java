package com.gaea.plugin.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.fasterxml.jackson.annotation.JsonIgnoreType;
import com.fasterxml.jackson.annotation.JsonInclude;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.List;

/**
 * PluginDescription
 * <p>
 *
 * @author LRR
 * @since 2025/4/27
 */
@Data
@JsonInclude(JsonInclude.Include.NON_NULL)
@NoArgsConstructor
@AllArgsConstructor
@JsonIgnoreProperties(ignoreUnknown = true)
public class PluginDescription {
    private String introduction;
    private List<String> coreFunctions;
    private List<String> functions;
    private List<String> applicationScenarios;
    private List<String> application;
    private List<Parameter> parameters;
    private List<String> usageGuide;
    private List<String> callSetps;
    private List<Faq> faq;
}
