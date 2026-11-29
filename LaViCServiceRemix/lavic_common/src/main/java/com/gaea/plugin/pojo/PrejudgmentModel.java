package com.gaea.plugin.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.fasterxml.jackson.annotation.JsonIgnoreType;
import com.fasterxml.jackson.annotation.JsonProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

/**
 * PrejudgmentModel
 * <p>
 *
 * @Description: TODO
 * @author：LRR
 * @date：2025/1/15
 */
@Data
@NoArgsConstructor
@AllArgsConstructor
@JsonIgnoreProperties(ignoreUnknown = true)
public class PrejudgmentModel {
    @JsonProperty("filterType")
    private String filterType;

    @JsonProperty("filtercode")
    private String filtercode;

    @JsonProperty("modelHttpurl")
    private String modelHttpurl;

    @JsonProperty("modelName")
    private String modelName;
}
