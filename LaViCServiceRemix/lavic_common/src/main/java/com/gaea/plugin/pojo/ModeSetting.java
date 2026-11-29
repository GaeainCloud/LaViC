package com.gaea.plugin.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.fasterxml.jackson.annotation.JsonIgnoreType;
import com.fasterxml.jackson.annotation.JsonProperty;
import lombok.Data;

/**
 * ModeSetting
 * <p>
 *
 * @Description: TODO
 * @author：LRR
 * @date：2025/1/15
 */
@Data
@JsonIgnoreProperties(ignoreUnknown = true)
public class ModeSetting {
    @JsonProperty("modeIndex")
    private int modeIndex;

    @JsonProperty("modeKeyword")
    private String modeKeyword;

    @JsonProperty("modeName")
    private String modeName;

    @JsonProperty("modeNameI18n")
    private String modeNameI18n;

    @JsonProperty("modeParamType")
    private String modeParamType;
}
