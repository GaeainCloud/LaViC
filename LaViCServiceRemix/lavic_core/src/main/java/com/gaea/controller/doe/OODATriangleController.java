package com.gaea.controller.doe;

import com.fasterxml.jackson.core.JsonProcessingException;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.agentinst.dto.AgentInstanceDto;
import com.gaea.cmo.exception.BusinessException;
import com.gaea.cmo.exception.ErrorCode;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.doe.neo4j.*;
import com.gaea.service.doe.OODAService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.RequestParam;
import org.springframework.web.bind.annotation.RestController;

import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.Set;

/**
 * The type Ooda triangle controller.
 */
@RestController
@Controller("OODA")
@Api(description = "OODA环", tags = "OODA环")
public class OODATriangleController {

    @Autowired
    private OODAService oodaService;


    /**
     * 根据DoE和批次查询doe运行
     *
     * @return ooda by do e and copy
     */
    @GetMapping("getOODAByDoEAndCopy")
    @ApiOperation("根据DoE运行Id和批次查询OODA环")
    public ResponseResult getOODAByDoEAndCopy(
            @RequestParam @ApiParam("doe运行唯一指纹") String recordSig) {
        List<OODATriangle> oodaTriangles = oodaService.getOODAByDoEAndCopy(recordSig);
        return ResponseResult.success(oodaTriangles);
    }

    /**
     * 根据DoE和批次查询doe运行
     *
     * @param oodaSig    the ooda sig
     * @return sim time by do e and copy
     */
    @GetMapping("getSimTimeByDoEAndCopy")
    @ApiOperation("根据DoE运行Id和批次查询想定时间")
    public ResponseResult getSimTimeByDoEAndCopy(
            @RequestParam @ApiParam("doe运行唯一指纹") String recordSig,
            @RequestParam @ApiParam("ooda唯一id") String oodaSig) {
        Set<String> simTimes = oodaService.getSimTimeByDoEAndCopy(recordSig, oodaSig);
        return ResponseResult.success(simTimes);
    }


    /**
     * 根据DoE和批次查询doe运行
     *

     * @param oodaSig    the ooda sig
     * @param simTime    the sim time
     * @return ooda by sim time
     */
    @GetMapping("getOODABySimTime")
    @ApiOperation("根据想定时间查询OODA")
    public ResponseResult getOODABySimTime(
            @RequestParam @ApiParam("副本批次号") String recordSig,
            @RequestParam @ApiParam("ooda唯一id") String oodaSig,
            @RequestParam @ApiParam("ooda唯一id") Double simTime) {
        String ooda = oodaService.getOODABySimTime(recordSig, oodaSig, simTime);

        //将ooda字符串转换为对象
        ObjectMapper mapper = new ObjectMapper();
        try {
            OODASnapshot oodaSnapshot = mapper.readValue(ooda, OODASnapshot.class);
            Set<Neo4jRelationShip> relationShips = oodaSnapshot.getRelationShips();
            Map<Long, Integer> countSums = new HashMap<>();
            int totalCount = 0;

            for (Neo4jRelationShip relationship : relationShips) {
                Long startId = relationship.getStart();
                NeoRelationshipProperty property = relationship.getProperties();
                if (property != null) {
                    int count = property.getCount();
                    totalCount += count;
                    countSums.merge(startId, count, Integer::sum);
                    countSums.put(startId, count);
                }

            }

            countSums.put(000000000L, totalCount);


        } catch (JsonProcessingException e) {
            throw new BusinessException(ErrorCode.BUSINESS_ERROR, "解析OODA数据失败", e);
        }
        return ResponseResult.success(ooda);
    }


    /**
     * 根据DoE和批次查询doe运行
     *
     * @param iffcode    the iffcode
     * @param isLeader   the is leader
     * @return ooda rate by do e and copy
     */
    @GetMapping("getOODARateByDoEAndCopy")
    @ApiOperation("根据doe、批次查询指标(体系贡献率、战损比、命中率)")
    public ResponseResult getOODARateByDoEAndCopy(
            @RequestParam @ApiParam("记录号") String recordSig,
            @RequestParam @ApiParam("参与方iffcode") String iffcode,
            @RequestParam @ApiParam("是否为导调方") Boolean isLeader) {
        if( recordSig==null){
            return ResponseResult.none("请检查参数信息");
        }

        List<OODATriangle> ooda = oodaService.getOODAByDoEAndCopy(recordSig);

        CombatMetric combatMetric = oodaService.getCombat(ooda, iffcode, isLeader);

        //计算战损比
        Map<String,Integer> killRadio = oodaService.getKillRadio(recordSig);

        combatMetric.setKillRadio(killRadio);

        return ResponseResult.success(combatMetric);

    }


    /**
     * 根据DoE和批次查询实例树
     *
     * @param iffcode    the iffcode
     * @param isLeader   the is leader
     * @return ooda agent inst
     */
    @GetMapping("getOodaAgentInst")
    @ApiOperation("查询OODA环的实例树")
    public ResponseResult getOodaAgentInst(
            @RequestParam @ApiParam("doe运行唯一指纹") String recordSig,
            @RequestParam @ApiParam("参与方iffcode") String iffcode,
            @RequestParam @ApiParam("是否为导调方") Boolean isLeader) {
        //构建返回的列表
        List<OODATriangle> ooda = oodaService.getOODAByDoEAndCopy(recordSig);

        List<AgentInstanceDto> agentInstanceDtos = oodaService.getAgentInstance(ooda,iffcode,isLeader);

        return ResponseResult.success(agentInstanceDtos);
    }
}
