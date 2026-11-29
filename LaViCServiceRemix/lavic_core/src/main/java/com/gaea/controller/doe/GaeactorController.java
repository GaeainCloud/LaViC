package com.gaea.controller.doe;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.doe.dto.ActionScript;
import com.gaea.doe.dto.OodaScript;
import com.gaea.doe.gaeactor.*;
import com.gaea.service.doe.GaeactorService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.http.ResponseEntity;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.util.HashMap;
import java.util.Map;

/**
 * GaeactorController
 * <p>
 * @author LRR
 * @since 2025/12/18
 */
@RestController
@Controller("gaeactor")
@Api(description = "引擎管理", tags = "引擎管理")
public class GaeactorController {
    @Autowired
    private GaeactorService gaeactorService;

    /**
     * 获取到目标列表
     * @param sensingAgent
     * @return
     */
    @PostMapping("SensingAgentQueryRunning")
    public ResponseResult sensingAgentQueryRunning(
            @RequestBody @ApiParam("实例Id") SensingAgent sensingAgent
    ){
        return gaeactorService.sensingAgentQueryRunning(sensingAgent);
    }


    /**
     * 获取到指派列表
     * @param sensingAgent
     * @return
     */
    @PostMapping("AttachAgentQueryRunning")
    public ResponseResult attachAgentQueryRunning(
            @RequestBody @ApiParam("实例Id") SensingAgent sensingAgent
    ){
        return gaeactorService.attachAgentQueryRunning(sensingAgent);
    }


    /**
     * 获取到指派列表
     * @param gaeactorTargetDto
     * @return
     */
    @PostMapping("TargetAgentQueryRunning")
    public ResponseResult targetAgentQueryRunning(
            @RequestBody @ApiParam("实例Id") GaeactorTargetDto gaeactorTargetDto
    ){
        return gaeactorService.targetAgentQueryRunning(gaeactorTargetDto);
    }


    /**
     * 子级或协作的挂载
     * @param gaeactorhandleAgents
     * @return
     */
    @PostMapping("setHandleAgents")
    public ResponseResult setHandleAgents(
            @RequestBody @ApiParam() GaeactorhandleAgents gaeactorhandleAgents
    ){
        return gaeactorService.setHandleAgents(gaeactorhandleAgents);
    }


    /**
     * 想定倍速设置
     * @param simulationCtrl
     * @return
     */
    @PostMapping("progressCtrl")
    public ResponseResult progressCtrl(
            @RequestBody @ApiParam() SimulationCtrl simulationCtrl
            ){
        return gaeactorService.progressCtrl(simulationCtrl);
    }

    /**
     * 获取到想定倍速
     * @param recordSig
     * @return
     */
    @GetMapping("getPrgCtrl")
    public ResponseResult getPrgCtrl(
            @RequestParam @ApiParam("记录Id") String recordSig
    ){
        return gaeactorService.getPrgCtrl(recordSig);
    }

    /**
     * 获取指定运行记录的权威实例状态快照。
     *
     * @param recordSig 运行记录Id
     * @return 引擎运行实例状态
     */
    @GetMapping("AgentRuntimeState")
    public ResponseResult agentRuntimeState(
            @RequestParam @ApiParam("记录Id") String recordSig
    ){
        return gaeactorService.agentRuntimeState(recordSig);
    }


    /**
     * 路径冲突检查
     * @param geoData
     * @return
     */
    @PostMapping("checkRoutePath")
    public ResponseResult checkRoutePath(
            @RequestBody @ApiParam("记录Id") GeoData geoData
    ){
        return gaeactorService.checkRoutePath(geoData);
    }


    /**
     * 通过agentsId查看感知域
     * @param sensingAgent
     * @return
     */
    @PostMapping("AgentQueryRunning")
    public ResponseResult agentQueryRunning(
            @RequestBody @ApiParam("实例Id") SensingAgent sensingAgent
    ){
        return gaeactorService.agentQueryRunning(sensingAgent);
    }


    /**
     * 触发动作
     * @param poiCmdDto
     * @return
     */
    @PostMapping("PoiCmd")
    public ResponseResult poiCmd(
            @RequestBody @ApiParam("动作信息") PoiCmdDto poiCmdDto
    ){
        return gaeactorService.poiCmd(poiCmdDto);
    }

    /**
     * 触发动作
     * @param poiCmdDto
     * @return
     */
    @PostMapping("PoiCmdRSA")
    public ResponseResult PoiCmdRSA(
            @RequestBody @ApiParam("动作信息") PoiCmdDto poiCmdDto
    ){
        return gaeactorService.PoiCmdRSA(poiCmdDto);
    }


    /**
     * 获取到甘特图数据
     * @param eventsPageDto
     * @return
     */
    @PostMapping("EventsPageQuery")
    public ResponseResult eventsPageQuery(
            @RequestBody @ApiParam("分页数据")  EventsPageDto eventsPageDto
    ){
        return gaeactorService.eventsPageQuery(eventsPageDto);
    }


    /**
     * 通过id查询航班信息
     * @param flightDto
     * @return
     */
    @PostMapping("FlightQuery")
    public ResponseResult flightQuery(
            @RequestBody @ApiParam("航班ID")  FlightDto flightDto
    ){
        return gaeactorService.flightQuery(flightDto);
    }


    /**
     * 根据实例id查询编队信息
     * @param sensingAgent
     * @return
     */
    @PostMapping("AgentFormationsQuery")
    public ResponseResult agentFormationsQuery(
            @RequestBody @ApiParam("实例ID")  SensingAgent sensingAgent
    ){
        return gaeactorService.agentFormationsQuery(sensingAgent);
    }

    /**
     * 根据实例id查询编队信息
     * @param formationDto
     * @return
     */
    @PostMapping("FormationsAgentsQuery")
    public ResponseResult formationsAgentsQuery(
            @RequestBody @ApiParam("编队信息")  GaeactorFormationDto formationDto
    ){
        return gaeactorService.formationsAgentsQuery(formationDto);
    }


    /**
     * 网络层数据获取
     * @param recordSig
     * @return
     */
    @GetMapping("getEdgeInfos")
    public ResponseResult getEdgeInfos(
            @RequestParam @ApiParam("记录Id") String recordSig
    ){
        return gaeactorService.getEdgeInfos(recordSig);
    }


    /**
     * 选择实例发送实例id以及感知域id获取到时域与频域数据
     * @param agentTransDto
     * @return
     */
    @PostMapping("AgentInfoTrans")
    public ResponseResult agentInfoTrans(
            @RequestBody @ApiParam("实例以及感知域信息")  AgentTransDto agentTransDto
    ){
        return gaeactorService.agentInfoTrans(agentTransDto);
    }

    /**
     * 设置感知域对应的某个目标
     * @param agentTransDto
     * @return
     */
    @PostMapping("AgentInfoTransTarget")
    public ResponseResult agentInfoTransTarget(
            @RequestBody @ApiParam("实例以及感知域信息")  AgentTransDto agentTransDto
    ){
        return gaeactorService.agentInfoTransTarget(agentTransDto);
    }


    /**
     * 获取到载波脉冲频率图表或增益衰减的数据
     * @param agentSensingmediaInfoDto
     * @return
     */
    @PostMapping("requestAgentSensingmediaInfo")
    public ResponseResult requestAgentSensingmediaInfo(
            @RequestBody @ApiParam("")  AgentSensingmediaInfoDto agentSensingmediaInfoDto
    ){
        return gaeactorService.requestAgentSensingmediaInfo(agentSensingmediaInfoDto);
    }


    /**
     * 校验动作脚本
     * @param actionScript
     * @return
     */
    @PostMapping("checkActionScript")
    public ResponseResult checkActionScript(
            @RequestBody @ApiParam("") ActionScript actionScript
    ){
        return gaeactorService.checkActionScript(actionScript);
    }


    /**
     * 校验ooda脚本
     * @param oodaScript
     * @return
     */
    @PostMapping("checkOODAScript")
    public ResponseResult checkOODAScript (
            @RequestBody @ApiParam("") OodaScript oodaScript
    ){
        return gaeactorService.checkOODAScript (oodaScript);
    }


}
