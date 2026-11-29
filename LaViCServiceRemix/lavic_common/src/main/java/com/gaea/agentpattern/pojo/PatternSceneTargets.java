package com.gaea.agentpattern.pojo;

import lombok.Data;

import java.util.List;

/**
 * The type Pattern scene targets.
 *
 * @Author lrr
 * @Date 2023 /9/7 15:23
 */
@Data
public class PatternSceneTargets {
    private String scntgtkey;
    private List<Double> position;
    private Double azimuth;
}
