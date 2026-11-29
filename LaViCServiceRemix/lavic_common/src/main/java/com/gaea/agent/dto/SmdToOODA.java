package com.gaea.agent.dto;

import com.gaea.agent.pojo.OODA;
import com.gaea.agent.pojo.Smd;
import lombok.Data;

import java.util.List;

/**
 * The type Smd to ooda.
 */
@Data
public class SmdToOODA {
    /**
     * 感知与列表信息
     */
    private List<Smd> smds;


    /**
     * OODA信息
     */
    private List<OODA> oodas;
}
