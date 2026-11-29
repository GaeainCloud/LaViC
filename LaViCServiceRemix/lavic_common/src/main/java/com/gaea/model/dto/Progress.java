package com.gaea.model.dto;

import lombok.Data;

import java.util.HashMap;
import java.util.Map;

/**
 * The type Progress.
 *
 * @Author lrr
 * @Date 2024 /2/28 13:16
 */
@Data
public class Progress {
    /**
     * The constant progresses.
     */
    public static Map<String,Double> progresses = new HashMap<String,Double>();
}
