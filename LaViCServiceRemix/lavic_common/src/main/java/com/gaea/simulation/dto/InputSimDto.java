package com.gaea.simulation.dto;


import com.gaea.agentpattern.pojo.PatternWayPoint;
import com.gaea.agentpattern.pojo.Timeline;
import lombok.Data;

import java.util.List;

/**
 * The type Input sim dto.
 *
 * @Author lrr
 * @Date 2024 /1/25 17:42 此类为向想定中导入数据的参数类 如果导入的内容为实例： 需要传参实例Id和想定Id 如果导入的内容为编队： 需要传参编队Id和想定Id 其中时间线与路径为可选字段，如果需要另外修改则需要传参。
 */
@Data
public class InputSimDto {
    /**
     * agentId
     */
    private String agentId;


    /**
     * 编队Id
     */
    private String formationSig;

    /**
     * 时间线
     */
    private List<Timeline> timelines;

    /**
     * 路径
     */
//    private List<Waypoint> wps;

    /**
     * 路径
     */
    private PatternWayPoint patternWayPoint;


    /**
     *  经度偏移量
     */
    private Double lonOffset;


    /**
     * 纬度偏移
     */
    private Double latOffset;



    /**
     * 想定ID
     */
    private String simulationSig;
}
