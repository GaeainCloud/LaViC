package com.gaea.agent.dto;


import com.gaea.agent.pojo.AgentWaypoint;
import com.gaea.agent.pojo.ModelUrlSymbol;
import com.gaea.agent.pojo.Poi;
import io.swagger.annotations.ApiModel;
import lombok.Data;

import java.util.List;

/**
 * The type Agent dto.
 *
 * @Author lrr
 * @Date 2023 /8/16 9:24 代理*
 */
@Data
@ApiModel("仿真模型DTO,用于编辑仿真模型")
public class AgentDto {


    /**
     * agent键
     * agentkey_12345abcde
     */
    private String agentKey;

    /**
     * AgentId
     */
    private String agentId ;


    private String agentOffsetKey;


    private  String agentType  = "" ;


    /**
     * agent名称
     */
    private String agentName = "" ;

    /**
     * 国际化Agent名称
     * 注意此国际化的名称，可以支持加载其他的多国语言包，用于快速仿真推演*
     */
    private String agentNameI18n   = "";

    /**
     * 标识符名称
     */
    private String agentKeyword = "";


    /**
     * 瘦的模型路径
     * */
    private String modelUrlSlim ="";

    /**`
     * 胖的模型路径
     * */
    private String modelUrlFat="";

    /**
     * 中等的模型路径
     */
    private String modelUrlMedium="";

    /**
     * pak路径
     */
    private String modelUrlPAK="";

    /**
     * 模型路径符号
     */
    private List<ModelUrlSymbol> modelUrlSymbols ;

    /**
     *航路点数组
     */
    private List<AgentWaypoint> waypoints ;


    /**
     * 兴趣点列表
     */
    private List<Poi> pois  ;


}

