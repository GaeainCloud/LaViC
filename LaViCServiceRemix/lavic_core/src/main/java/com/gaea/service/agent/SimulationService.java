package com.gaea.service.agent;

import com.gaea.agent.dto.MergeSimulationDto;
import com.gaea.agent.pojo.Agent;
import com.gaea.agent.pojo.Doctrine;
import com.gaea.agentinst.dto.AgentInstanceDto;
import com.gaea.agentinst.dto.FormationMemberDto;
import com.gaea.agentinst.pojo.AgentInstance;
import com.gaea.agentpattern.pojo.AgentRunningPattern;
import com.gaea.build.BuildAgent;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.simulation.dto.ExportSimulation;
import com.gaea.simulation.pojo.Simulation;
import com.gaea.simulation.pojo.WeatherModel;
import com.gaea.user.pojo.TenantSimulation;
import org.springframework.data.domain.Page;
import org.springframework.http.ResponseEntity;

import java.io.IOException;
import java.util.List;
import java.util.Map;

/**
 * The interface Simulation service.
 *
 * @Author lrr
 * @Date 2024 /1/27 18:06
 */
public interface SimulationService {

    /**
     * 添加体系推演对象
     *
     * @param sysOfSysStep the sys of sys step
     * @return simulation
     */
    Simulation saveSimulation(Simulation sysOfSysStep);

    /**
     * 分页查询
     *
     * @param pageNum  the page num
     * @param pageSize the page size
     * @param status   the status
     * @param order    the order
     * @return all simulation
     */
    Page<Simulation> getAllSimulation(String pageNum, String pageSize,String status,String order, String userId,String findUserId,String simulationName,Integer simulationTag,String businessType);


    /**
     * 根据id查询
     *
     * @param key the key
     * @return simulation by id
     */
    Simulation getSimulationById(String key);

    /**
     * 根据id删除
     *
     * @param key the key
     */
    void deleteSimulationById(String key);

    /**
     * 根据想定获取实例、Agent相关信息
     *
     * @param simulation the simulation
     * @return agent inst and pattern
     */
    ExportSimulation getAgentInstAndPattern(Simulation simulation,String simulationUrl, String zipName);

    /**
     * 导入想定
     *
     * @param unzipUrl the unzip url
     * @param userId   the user id
     * @return string
     */
    ResponseResult inputSimulation(String unzipUrl, String userId) throws IOException;

    /**
     * 想定发布
     *
     * @param smiSig the smi sig
     * @param userId the user id
     * @return simulation
     */
    Simulation publishSim(String smiSig, String userId);

    /**
     * 合并想定
     *
     * @param mergeSimulationDto the merge simulation dto
     * @param userId             the user id
     * @return simulation
     */
    Simulation mergeSimulation(MergeSimulationDto mergeSimulationDto, String userId);

    /**
     * 拆分想定
     *
     * @param mergeSimulationDto the merge simulation dto
     * @param userId             the user id
     * @return list
     */
    List<Simulation> splitSimulation(List<MergeSimulationDto> mergeSimulationDto, String userId);

    /**
     * 从想定中获取编队信息
     *
     * @param simulation the simulation
     * @param userId     the user id
     * @return formations
     */
    Simulation getFormations(Simulation simulation,String userId);

    /**
     * 删除想定下的实例
     *
     * @param key     the key
     * @param instKey the inst key
     * @return simulation
     */
    Simulation deleteInstInSimulation(String key, String instKey);



    /**
     * 获取想定中与编队中的重复实例
     *
     * @param simulationId the simulation id
     * @return unrepeated agent inst
     */
    List<AgentInstance> getUnrepeatedAgentInst(String simulationId);

    /**
     * Temp get all sim.
     *
     * @param tenantId the tenant id
     */
    void tempGetAllSim(String tenantId);

    /**
     * 根据想定id查询实例
     *
     * @param key     the key
     * @param campSig the camp sig
     * @return instance by s id
     */
    ResponseResult getInstanceBySid(String key, String campSig);

    /**
     * 根据租户Id查询想定
     *
     * @param tenantIds the tenant ids
     * @return tenant agent by tenant id
     */
    List<TenantSimulation> getTenantAgentByTenantId(List<String> tenantIds);

    /**
     * 删除想定下的编队
     *
     * @param key         the key
     * @param formationId the formation id
     * @return simulation
     */
    Simulation deleteFormationInSim(String key, String formationId);


    /**
     * 从某个想定的编队中移除实例
     *
     * @param key         the key
     * @param formationId the formation id
     * @param instKey     the inst key
     * @return simulation
     */
    Simulation deleteInstFromFormation(String key, String formationId, String instKey);

    /**
     * 向想定中某一个编队下添加实例
     *
     * @param memberDto the member dto
     * @return simulation
     */
    Simulation saveAgentInstToFormation(FormationMemberDto memberDto);



    /**
     * 获取打开的想定下的实例树
     * @return
     */
    List<AgentInstanceDto> getOpenSimInstance();

    /**
     * 获取当前启动的想定
     * @return
     */
    Simulation getSelectedSysOfSys(String userId);

    Map<String, Agent> getDebugInstanceBySId(String key);

    void selectSim(String smiSig, String userId);

    List<Doctrine> getDoctrineBySid(String key);

    List<AgentRunningPattern> getRunPatternBySid(String key);

    /**
     * 复制想定
     * @param simulationSig
     * @param userId
     * @return
     */
    Simulation copySimulation(String simulationSig, String userId);


    boolean isAccess(String simulationSig, String userId);

    ResponseEntity batchExportSimulationAndAgent();

    Simulation saveWeatherModel(String simulationSig, WeatherModel weatherModel);

    Simulation updateWeatherModel(String simulationSig, WeatherModel weatherModel);

    Simulation deleteWeatherModel(String simulationSig, String weatherModelSig);


    /**
     * 想定/体系推演对象下新增建筑
     */
    ResponseResult saveSimulationBuild(String  simulationSig,String buildSig, String userId);

    /**
     * 想定/体系推演对象下更新建筑
     */
    ResponseResult updateSimulationBuild(String simulationSig, BuildAgent build, String userId);


    /**
     * 想定/体系推演对象下删除建筑
     */
    ResponseResult deleteSimulationBuild(String simulationSig, String buildId, String userId);

    /**
     * 查询想定/体系推演对象下建筑
     */
    ResponseResult getSimulationBuildById(String simulationSig, String buildId);

    /**
     * 查询想定/体系推演对象下建筑列表
     */
    ResponseResult getAllSimulationBuild(String simulationSig);

    /** 向想定添加已有高程资产。 */
    ResponseResult saveSimulationElevationAsset(String simulationSig, String elevationSig, String userId);

    /** 从想定移除高程资产，仅解除关联。 */
    ResponseResult deleteSimulationElevationAsset(String simulationSig, String elevationSig, String userId);

    /** 查询想定已添加的全部高程资产。 */
    ResponseResult getAllSimulationElevationAsset(String simulationSig);

}
