package com.gaea.service.doe;


import com.gaea.check.pojo.SchemaError;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.doe.dto.CtrlParam;
import com.gaea.doe.dto.InputVarSelectionDto;
import com.gaea.doe.dto.StartParam;
import com.gaea.doe.dto.StopParam;
import com.gaea.doe.gaeactor.DoEConfigDto;
import com.gaea.doe.pojo.DoEConfig;
import com.gaea.doe.pojo.DoeInstanceConnect;
import com.gaea.simulation.pojo.Simulation;
import com.networknt.schema.ValidationMessage;
import org.springframework.data.domain.Page;
import org.springframework.http.ResponseEntity;
import org.springframework.web.multipart.MultipartFile;
import org.springframework.web.servlet.mvc.method.annotation.SseEmitter;

import java.util.List;
import java.util.Map;
import java.util.Set;

/**
 * Doe接口
 * @author lrr
 * @date 2023 /8/16 10:10
 */
public interface DoeConfigService {

    DoEConfig update(DoEConfig doeConfig);

    /**
     * Save doe do e config.
     *
     * @param doeConfig the do e config
     * @param userId    the user id
     * @return the do e config
     */
    ResponseResult saveDoe(DoEConfig doeConfig, String userId);


    /**
     * Save one doe do e config.
     *
     * @param simulationId the simulation id
     * @return the do e config
     */
    DoEConfig saveOneDoe(String simulationId);


    /**
     * Save doe life cycle do e config.
     *
     * @param doeConfig the doe config
     * @param userId    the user id
     * @return the do e config
     */
    DoEConfig saveDoeLifeCycle(DoEConfig doeConfig,String userId);




    /**
     * Gets all doe.
     *
     * @param pageNum  the page num
     * @param pageSize the page size
     * @param userId   the user id
     * @return the all doe
     */
    Page<DoEConfig> getAllDoe(String pageNum, String pageSize, String userId);


    /**
     * Gets doe by id.
     *
     * @param doeSig the doe sig
     * @return the doe by id
     */
    DoEConfig getDoeById(String doeSig);

    /**
     * Gets doe by simulation id.
     *
     * @param simulationId the simulation id
     * @return the doe by simulation id
     */
    DoEConfig getDoeBySimulationId(String simulationId);


    /**
     * Gets all doe by simulation id.
     *
     * @param simulationKey the simulation key
     * @return the all doe by simulation id
     */
    List<DoEConfig> getAllDoeBySimulationId(String simulationKey);


    /**
     * Delete doe by id boolean.
     *
     * @param doeSig the doe sig
     * @return the boolean
     */
    boolean deleteDoeById(String doeSig);


    /**
     * 根据想定id删除DOe
     * @param simulationKey
     * @return
     */
    boolean deleteDoeBySimulationId(String simulationKey);


    /**
     * Publish doe list.
     *
     * @param simulation the simulation
     * @return the list
     */
    ResponseResult publishDoe(Simulation simulation);

    /**
     * Check data map.
     *
     * @param configId the config id
     * @return the map
     */
    Map<String,List<SchemaError>> checkData(String configId);




    /**
     * Input do e object.
     *
     * @param file   the file
     * @param userId the user id
     * @return the object
     */
    ResponseResult inputDoE(MultipartFile file, String userId);

    /**
     * Check input do e data int.
     *
     * @param file   the file
     * @param userId the user id
     * @return the int
     */
    ResponseResult checkInputDoeData(MultipartFile file, String userId);

    /**
     * 判断DoE是否已经存在
     * @param file 上传的Doe文件
     * @return ResponseResult Doe是否存在的提示
     */
    ResponseResult isDoeExist(MultipartFile file);

    /**
     * 添加输入参数
     * @param inputVarSelectionDto  输入参数
     * @param userId 用户Id
     * @return 添加输入参数后的Doe
     */
    DoEConfig saveInputVar(InputVarSelectionDto inputVarSelectionDto, String userId);



    /**
     * Doe inst data response entity.
     *
     * @param recordSig the config id
     * @return the response entity
     */
    ResponseEntity<Object> doeInstData(String recordSig);



    /**
     * Enable start boolean.
     *
     * @param userId the user id
     * @return the boolean
     */
    boolean canStartNewSimulation(String userId);

    /**
     * Gets do e runtime instance.
     *
     * @param simulationSig the simulation sig
     * @return the do e runtime instance
     */
    List<DoeInstanceConnect> getDoeRuntimeInstance(String simulationSig);



    /**
     * Gets container status.
     *
     * @param simulationSig the simulation sig
     * @return the container status
     */
    void getContainerStatus(SseEmitter emitter,String simulationSig, String doeInstSig);




    /**
     * Gets run do e.
     *
     * @return the run do e
     */
    List<String>  getRunDoE();


    /**
     * Start simulation do e copy file.
     *
     * @param startParam the simulation id
     * @param userId       the user id
     * @return the do e copy file
     */
    ResponseResult startSimulation(StartParam startParam, String userId);


    /**
     * Stop doe by sig boolean.
     *
     * @return the boolean
     */
    void stopSimulation(StopParam stopParam,SseEmitter emitter);



    /**
     * 运行时导入装备
     * @param agentId 实例Id
     * @param simulationSig 想定Id
     * @return 提示信息
     */
    String appendAgentInstRunning(String agentId, String simulationSig);

    /**
     * 暂停一个运行样式
     * @param ctrlParam Doe唯一值
     * @return 暂停是否成功的提示
     */
    ResponseResult pauseSimulation(CtrlParam  ctrlParam);



    /**
     * 重启一个运行样式
     * @param ctrlParam Doe的唯一值
     * @return 重启是否成功的提示
     */
    public ResponseResult resumeSimulation(CtrlParam ctrlParam);



    /**
     * 获取想定/doe启动后的连接信息
     * @param simulationSig
     * @param recordSig
     * @return
     */
    ResponseResult getSimulationPort(String simulationSig, String recordSig);

    SseEmitter getStartSse(String recordSig);
}
