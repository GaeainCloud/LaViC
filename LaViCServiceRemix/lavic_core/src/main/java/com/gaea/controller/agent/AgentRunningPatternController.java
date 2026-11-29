package com.gaea.controller.agent;


import com.gaea.agent.pojo.Agent;
import com.gaea.agent.pojo.ChildVolumeOffset;
import com.gaea.agent.pojo.SubAgent;
import com.gaea.agent.pojo.Waypoint;
import com.gaea.agentinst.pojo.AgentInstance;
import com.gaea.agentpattern.dto.PatternWayPointDto;
import com.gaea.agentpattern.pojo.AgentRunningPattern;
import com.gaea.agentpattern.pojo.AsmOffset;
import com.gaea.agentpattern.pojo.PatternAgent;
import com.gaea.agentpattern.pojo.PatternWayPoint;
import com.gaea.cmo.exception.BusinessException;
import com.gaea.cmo.exception.ErrorCode;
import com.gaea.cmo.util.GaeactorUtil;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.doe.gaeactor.AgentPatternDto;
import com.gaea.doe.gaeactor.AgentPatternStatus;
import com.gaea.service.agent.AgentInstanceService;
import com.gaea.service.agent.AgentRunningPatternService;
import com.gaea.service.agent.AgentService;
import com.gaea.simulation.dto.InputSimDto;
import com.gaea.simulation.pojo.Simulation;
import com.gaea.util.CommonUtil;
import com.google.gson.Gson;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.BeanUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.util.ArrayList;
import java.util.List;
import java.util.Optional;

/**
 * The type Agent running pattern controller.
 *
 * @Author lrr
 * @Date 2023 /9/7 15:01
 */

/**
 * @Description: 运行样式控制器
 * @Author: lrr
 * @Date: 2023 /9/7 15:01
 */
@RestController
@Controller("agentPattern")
@Api(description = "装备运行样式管理：负责装备运行样式的创建、配置和管理", tags = "装备运行样式管理")
public class AgentRunningPatternController {
    private static final Logger log = LoggerFactory.getLogger(AgentRunningPatternController.class);

    @Autowired
    private AgentRunningPatternService agentRunningPatternService;
    @Autowired
    private GaeactorUtil gaeactorUtil;



    /**
     * 添加Agent运行样式
     *
     * @param
     * @return response result
     */
    @PostMapping("/copyData")
    @ApiOperation(value = "创建运行样式", notes = "创建新的装备运行样式配置")
    public ResponseResult copyData(
            @RequestParam @ApiParam(value = "用户id") String userId,
            @RequestParam @ApiParam(value = "想定Id") String simulationId
            ) {
        List<AgentRunningPattern> agentRunningPattern = agentRunningPatternService.copyData(userId,simulationId);
        return ResponseResult.success(agentRunningPattern);
    }





    /**
     * 添加Agent运行样式
     *
     * @param agentRunningPattern the agent running pattern
     * @return response result
     */
    @PostMapping("/saveAgentPattern")
    @ApiOperation(value = "创建运行样式", notes = "创建新的装备运行样式配置")
    public ResponseResult saveAgentPattern(
        @RequestBody @ApiParam(value = "运行样式对象") AgentRunningPattern agentRunningPattern,
        @RequestHeader("X-UserId") String userId) {
        agentRunningPattern = agentRunningPatternService.saveAgentPattern(agentRunningPattern,userId);
        if (agentRunningPattern != null) {
            return ResponseResult.success(agentRunningPattern.getPatternSig());
        } else {
            return ResponseResult.error("添加失败");
        }
    }


    /**
     * 查询所有Agent运行样式
     *
     * @return all agent pattern
     */
    @GetMapping("/getAllAgentPattern")
    @ApiOperation(value = "查询运行样式列表", notes = "分页查询所有装备运行样式")
    public ResponseResult getAllAgentPattern(
        @RequestParam(required = true, defaultValue = "1") @ApiParam(value = "当前页码") String pageNum,
        @RequestParam(required = true, defaultValue = "10") @ApiParam(value = "每页条数") String pageSize,
        @RequestParam(required = false) @ApiParam("运行样式名称") String patternName,
        @RequestHeader("X-UserId") String userId) {
        List<AgentRunningPattern> allAgentPattern = agentRunningPatternService.getAllAgentPattern();
        if (allAgentPattern != null && allAgentPattern.size() > 0) {
            return ResponseResult.success(allAgentPattern);
        } else {
            return ResponseResult.error("暂无Agent运行样式数据");
        }
    }


    /**
     * 修改Agent运行样式
     *
     * @param agentRunningPattern the agent running pattern
     * @return response result
     */
    @PostMapping("/updateAgentPattern")
    @ApiOperation(value = "更新运行样式", notes = "修改现有的装备运行样式配置")
    public ResponseResult updateAgentPattern(
        @RequestBody @ApiParam(value = "运行样式对象") AgentRunningPattern agentRunningPattern) {
        agentRunningPattern = agentRunningPatternService.updateAgentPattern(agentRunningPattern);
        if (agentRunningPattern != null) {
            return ResponseResult.success(agentRunningPattern);
        } else {
            return ResponseResult.error("添加失败");
        }
    }


    /**
     * 更新运行样式初始速度
     * @param patternSig
     * @param agentId
     * @param speed
     * @return
     */
    @PostMapping("/updateSpeed")
    @ApiOperation(value = "更新运行样式初始速度", notes = "更新运行样式初始速度")
    public ResponseResult updateSpeed(
            @RequestParam @ApiParam(value = "运行样式Id") String  patternSig,
            @RequestParam @ApiParam(value = "运行样式对象") String agentId,
            @RequestParam @ApiParam(value = "运行样式对象") Double speed
    ) {
        AgentRunningPattern agentRunningPattern = agentRunningPatternService.updateSpeed(patternSig,agentId,speed);
        if (agentRunningPattern != null) {
            return ResponseResult.success(agentRunningPattern);
        } else {
            return ResponseResult.error("添加失败");
        }
    }


    /**
     * 修改Agent运行样式下的某一个航路
     *
     * @param patternWayPointDto the pattern way point dto
     * @return response result
     */
    @PostMapping("/updateWayPoint")
    @ApiOperation("修改Agent运行样式下的某一个航路")
    public ResponseResult updateWayPoint(@RequestBody @ApiParam("Agent运行样式") PatternWayPointDto patternWayPointDto) {
        AgentRunningPattern agentPattern = agentRunningPatternService.updateWaypoint(patternWayPointDto);

        if (agentPattern != null) {
            return ResponseResult.success(agentPattern);
        } else {
            return ResponseResult.error("添加失败");
        }
    }

    /**
     * * 修改Agent运行样式下默认的航路
     *
     * @param patternSig the pattern sig
     * @param agentId    the agent id
     * @param wpsIndex   the wps index
     * @return response result
     */
    @PostMapping("/updateWpsActivate")
    @ApiOperation("修改Agent运行样式下默认的航路")
    public ResponseResult updateWpsActivate(
            @RequestParam @ApiParam("Agent运行样式id") String patternSig,
            @RequestParam @ApiParam("Agent运行样式id") String agentId,
            @RequestParam @ApiParam("选择要激活的航路索引") int wpsIndex
    ) {
        AgentRunningPattern agentPattern = agentRunningPatternService.updateWpsActivate(patternSig,agentId,wpsIndex);
        if (agentPattern != null) {
            return ResponseResult.success(agentPattern);
        } else {
            return ResponseResult.error("添加失败");
        }
    }

    /**
     * 向Agent运行样式下添加的航路
     *
     * @param patternWayPointDto the pattern way point dto
     * @return response result
     */
    @PostMapping("/saveWayPoint")
    @ApiOperation("向Agent运行样式下添加的航路")
    public ResponseResult saveWayPoint(@RequestBody @ApiParam("Agent运行样式") PatternWayPointDto patternWayPointDto) {
        AgentRunningPattern agentPattern = agentRunningPatternService.saveWayPoint(patternWayPointDto);
        if (agentPattern != null) {
            return ResponseResult.success(agentPattern);
        } else {
            return ResponseResult.error("添加失败");
        }
    }


    /**
     * 删除Agent运行样式下的某一个航路
     *
     * @param patternSig the pattern sig
     * @param agentId    the agent id
     * @param wpsKey     the wps key
     * @return response result
     */
    @PostMapping("/deleteWayPoint")
    @ApiOperation("删除Agent运行样式下的某一个航路")
    public ResponseResult deleteWayPoint(
            @RequestParam @ApiParam("Agent运行样式id") String patternSig,
            @RequestParam @ApiParam("实例id") String agentId,
            @RequestParam @ApiParam("路径id") String wpsKey) {
        AgentRunningPattern agentPattern = agentRunningPatternService.getAgentPattern(patternSig);
        List<PatternAgent> patternAgents = agentPattern.getPatternAgents();

        Optional<PatternAgent> first = patternAgents.stream()
                .filter(patternAgent -> patternAgent.getAgentId().equals(agentId))
                .findFirst();

        if (first.isPresent()) {
            PatternAgent patternAgent = first.get();
            Integer waypointsIndexActive = patternAgent.getWaypointsIndexActive();
            List<PatternWayPoint> patternWayPoints = patternAgent.getWaypoints();

            Optional<PatternWayPoint> firstWps = patternWayPoints.stream()
                    .filter(wayPoint -> wayPoint.getWpsKey().equals(wpsKey))
                    .findFirst();
            PatternWayPoint targetWps = firstWps.get();
            int i = patternWayPoints.indexOf(targetWps);

            if (waypointsIndexActive == i) {
                return ResponseResult.none("选中的航路点为当前活跃航路点不可删除");
            } else if (waypointsIndexActive > i) {
                patternWayPoints.removeIf(patternWayPoint -> patternWayPoint.getWpsKey().equals(wpsKey));
                patternAgent.setWaypointsIndexActive(waypointsIndexActive - 1);
            } else {

                patternWayPoints.removeIf(patternWayPoint -> patternWayPoint.getWpsKey().equals(wpsKey));
                patternAgent.setWaypointsIndexActive(i - 1);
            }
        }

        agentPattern = agentRunningPatternService.updateAgentPattern(agentPattern);
        if (agentPattern != null) {
            return ResponseResult.success(agentPattern);
        } else {
            return ResponseResult.error("添加失败");
        }
    }



    /**
     * 新建运行样式，设置agentId
     * 设置航路点
     *
     * @param inputSimInfo the input sim info
     * @return agent id with wps
     */
    @PostMapping("/setAgentIdWithWps")
    @ApiOperation("根据agentId新建运行样式，设置agentId，并设置wps")
    public ResponseResult setAgentIdWithWps(@RequestBody @ApiParam("时间线") InputSimDto inputSimInfo) {
        Simulation simulation = agentRunningPatternService.inputAgentInstWithWps(inputSimInfo);

        if (simulation != null) {
            return ResponseResult.success(simulation);
        } else {
            return ResponseResult.error("添加失败");
        }
    }


    /**
     * 导入编队编成到想定中
     *
     * @param inputSimInfo the input sim info
     * @return response result
     */
    @PostMapping("/inputFormationWithWps")
    @ApiOperation("导入编队编成到想定中，设置agentId，并设置wps")
    public ResponseResult inputFormationWithWps(@RequestBody @ApiParam("时间线") InputSimDto inputSimInfo) {
        Simulation simulation = agentRunningPatternService.inputFormation(inputSimInfo);
        if (simulation != null) {
            return ResponseResult.success(simulation);
        } else {
            return ResponseResult.error("添加失败");
        }
    }


    /**
     * 根据id查询Agent
     *
     * @param id the id
     * @return agent pattern by id
     */
    @GetMapping("/getAgentPatternById")
    @ApiOperation(value = "查询运行样式详情", notes = "根据ID查询装备运行样式的详细信息")
    public ResponseResult getAgentPatternById(
        @RequestParam @ApiParam(value = "运行样式ID") String id) {
        AgentRunningPattern agentRunningPattern = agentRunningPatternService.getAgentPattern(id);
        if (agentRunningPattern != null) {
            return ResponseResult.success(agentRunningPattern);
        } else {
            return ResponseResult.error("暂无数据");
        }
    }


    /**
     * 查询指定运行样式下的指定实例
     *
     * @param patternId the pattern id
     * @param agentId   the agent id
     * @return inst by pattern id
     */
    @GetMapping("getInstByPatternId")
    @ApiOperation("查询指定运行样式下的指定实例")
    public ResponseResult getInstByPatternId(@RequestParam @ApiParam("Agent运行样式id") String patternId,
                                             @RequestParam @ApiParam("实例ID") String agentId) {

        System.out.println(patternId);
        AgentRunningPattern agentRunningPattern = agentRunningPatternService.getAgentPattern(patternId);
        if (agentRunningPattern == null) {
            return ResponseResult.error("Agent运行样式id不正确");
        }
        List<PatternAgent> patternAgents = agentRunningPattern.getPatternAgents();
        Optional<PatternAgent> first = patternAgents.stream().filter(patternAgent -> patternAgent.getAgentId().equals(agentId)).findFirst();
        if (first != null) {
            return ResponseResult.success(first.get());
        } else {
            return ResponseResult.error("暂无数据");
        }
    }


    /**
     * 修改Agent运行样式下的某一个实例
     *
     * @param agentRunningPattern the agent running pattern
     * @return response result
     */
    @PostMapping("/updateInstInPattern")
    @ApiOperation("修改Agent运行样式下的某一个实例")
    public ResponseResult updateInstInPattern(@RequestBody @ApiParam("Agent运行样式") AgentRunningPattern agentRunningPattern) {
        AgentRunningPattern agentPattern = agentRunningPatternService.updateInstInPattern(agentRunningPattern);

        return ResponseResult.success(agentPattern);
    }



    /**
     * 新建一个运行样式并把数据发给gaeactor
     * 运行时添加运行样式
     *
     * @param agentId     the id
     * @param gaeactorUrl the gaeactor url
     * @return agent pattern by id send to gaeactor
     */
    @GetMapping("createPatternSendGaeactor")
    @ApiOperation("新建一个运行样式并把数据发给gaeactor")
    public ResponseResult createPatternSendGaeactor(
            @RequestParam @ApiParam("实例ID") String agentId,
            @RequestParam @ApiParam("gaeactor的ip端口") String gaeactorUrl,
            @RequestParam @ApiParam("想定Id") String simulationSig) {
        System.out.println("-----------------------------------运行样式------------------------------------------");
        ResponseResult result = agentRunningPatternService.createPatternSendGaeactor(agentId,gaeactorUrl,simulationSig);
        return ResponseResult.success(result);
    }


    /**
     * 查询Agent运行样式状态
     *
     * @param id          the id
     * @param gaeactorUrl the gaeactor url
     * @return agent pattern status
     */
    @GetMapping("getAgentPatternStatus")
    @ApiOperation("根据id查询Agent运行样式运行状态")
    public ResponseResult getAgentPatternStatus(
            @RequestParam @ApiParam("Agent运行样式id") String id,
            @RequestParam @ApiParam("gaeactor的ip端口") String gaeactorUrl) {
        Gson gson = new Gson();

        AgentPatternDto agentPatternVo = new AgentPatternDto();
        agentPatternVo.getAgentRuntimeIds().add(id);

        AgentPatternStatus agentRuntimeStatus = null;
        try {
            String response = gaeactorUtil.agentRuntimeQuery(agentPatternVo, gaeactorUrl);
            agentRuntimeStatus = gson.fromJson(response, AgentPatternStatus.class);
        } catch (Exception e) {
            log.error("Failed to query agent pattern status, id={}, gaeactorUrl={}", id, gaeactorUrl, e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "连接Gaeaactor失败", e);
        }

        return ResponseResult.success(agentRuntimeStatus);
    }


    /**
     * 根据id删除Agent运行样式
     *
     * @param id the id
     * @return response result
     */
    @PostMapping("/deleteAgentPattern")
    @ApiOperation(value = "删除运行样式", notes = "删除指定的装备运行样式配置")
    public ResponseResult deleteAgentPattern(
        @RequestParam @ApiParam(value = "运行样式ID") String id) {
        if (agentRunningPatternService.deleteAgentPattern(id)) {
            return ResponseResult.success("删除成功");
        } else {
            return ResponseResult.error("删除失败");
        }
    }


}
