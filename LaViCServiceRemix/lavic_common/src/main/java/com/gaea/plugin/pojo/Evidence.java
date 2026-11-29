package com.gaea.plugin.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.fasterxml.jackson.annotation.JsonIgnoreType;
import com.fasterxml.jackson.annotation.JsonProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

/**
 * Evidence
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
public class Evidence {
    @JsonProperty("evddesc")
    private String evddesc;

    @JsonProperty("evddescI18n")
    private String evddescI18n;

    @JsonProperty("evdsig")
    private String evdsig;
}
