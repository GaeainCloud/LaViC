package com.gaea.plugin.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.fasterxml.jackson.annotation.JsonIgnoreType;
import lombok.Data;

/**
 * Parameter
 * <p>
 *
 * @author LRR
 * @since 2025/4/27
 */
@Data
@JsonIgnoreProperties(ignoreUnknown = true)
public class Parameter {

    private String name;
    private String value;
}
