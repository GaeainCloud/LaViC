package com.gaea.doe.dto;

import lombok.Data;

import java.util.List;

/**
 * OodaScript
 * <p>
 * @author LRR
 * @since 2026/1/19
 */
@Data
public class OodaScript {
    private String scriptId;

    private Integer scriptLang;

    private Integer oodaVersion;

    private Boolean oodaActivated;

    private Integer oodaUsageFilter;

    private List<String> oodaScript;
}
