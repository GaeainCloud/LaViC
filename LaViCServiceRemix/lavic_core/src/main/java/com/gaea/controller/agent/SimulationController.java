package com.gaea.controller.agent;

import com.gaea.agent.dto.AgentKeyDto;
import com.gaea.agent.dto.MergeSimulationDto;
import com.gaea.agent.pojo.Agent;
import com.gaea.agent.pojo.Doctrine;
import com.gaea.agentinst.dto.AgentInstanceDto;
import com.gaea.agentinst.dto.FormationMemberDto;
import com.gaea.agentinst.pojo.AgentInstance;
import com.gaea.agentinst.pojo.Formation;
import com.gaea.agentinst.pojo.FormationMember;
import com.gaea.agentpattern.dto.RunningPatternDto;
import com.gaea.agentpattern.pojo.AgentRunningPattern;
import com.gaea.build.BuildAgent;
import com.gaea.cmo.exception.BusinessException;
import com.gaea.cmo.exception.ErrorCode;
import com.gaea.cmo.pojo.SimulationStatus;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.cmo.util.ZipUtil;
import com.gaea.eval.dto.EvalTemplateDto;
import com.gaea.service.agent.AgentInstanceService;
import com.gaea.service.agent.SimulationService;
import com.gaea.service.doe.DoeConfigService;
import com.gaea.simulation.dto.CriterionDetailDto;
import com.gaea.simulation.dto.ExportSimulation;
import com.gaea.simulation.dto.ExportSimulationParams;
import com.gaea.simulation.pojo.*;
import com.gaea.user.pojo.TenantSimulation;
import com.gaea.user.vo.VersionData;
import com.gaea.util.CommonUtil;
import com.gaea.util.DirectoryUtil;
import com.gaea.util.ExportUtil;
import com.gaea.util.VersionUtil;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.BeanUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.http.HttpStatus;
import org.springframework.http.ResponseEntity;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;
import org.springframework.web.multipart.MultipartFile;

import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.nio.file.StandardCopyOption;
import java.time.LocalDateTime;
import java.time.format.DateTimeFormatter;
import java.util.*;
import java.util.stream.Collectors;

/**
 * The type Simulation controller.
 *
 * @Author lrr
 * @Date 2024 /1/27 18:06
 */
@RestController
@Controller("simulation")
@Api(description = "体系推演对象（agent想定）", tags = "体系推演对象（agent想定）")
public class SimulationController {
    private static final Logger log = LoggerFactory.getLogger(SimulationController.class);

    @Autowired
    private SimulationService simulationService;
    @Autowired
    private AgentInstanceService agentInstanceService;
    @Autowired
    private DoeConfigService doeConfigService;
    @Autowired
    private ExportUtil exportUtil;
    @Autowired
    private DirectoryUtil directoryUtil;
    @Autowired
    private VersionUtil versionUtil;


    /**
     * 做数据修复接口
     * 添加租户与Agent关系
     *
     * @param tenantId the tenant id
     * @return response result
     */
    @PostMapping("saveTenantSimulation")
    @ApiOperation("添加租户与想定关系")
    public ResponseResult saveTenantSimulation(@RequestParam String tenantId) {
        simulationService.tempGetAllSim(tenantId);
        return ResponseResult.success("");
    }




    /**
     * 批量导出想定和Agent
     * @return
     */
    @ApiOperation(value = "批量导出想定和Agent")
    @PostMapping("batchExportSimulationAndAgent")
    public ResponseEntity batchExportSimulationAndAgent(){
        return simulationService.batchExportSimulationAndAgent();
    }


    /**
     * 合并想定
     *
     * @param mergeSimulationDto the merge simulation dto
     * @param userId             the user id
     * @return response result
     */
    @ApiOperation("合并想定")
    @PostMapping("/mergeSimulation")
    public ResponseResult mergeSimulation(
            @RequestBody @ApiParam("新的想定信息") MergeSimulationDto mergeSimulationDto,
            @RequestHeader("X-UserId") String userId) {
        Simulation simulation = simulationService.mergeSimulation(mergeSimulationDto, userId);
        return ResponseResult.success(simulation);
    }


    /**
     * 拆分想定
     */
    @ApiOperation("拆分想定")
    @PostMapping("/splitSimulation")
    public ResponseResult splitSimulation(
            @RequestBody @ApiParam("新的想定信息") List<MergeSimulationDto> mergeSimulationDto,
            @RequestHeader("X-UserId") String userId) {
        List<Simulation> simulations = simulationService.splitSimulation(mergeSimulationDto, userId);
        return ResponseResult.success(simulations);
    }


    /**
     * 想定发布
     *
     * @param SmiSig the smi sig
     * @param userId the user id
     * @return response result
     */
    @PostMapping("publishSim")
    @ApiOperation("发布想定")
    public ResponseResult publishSim(
            @RequestParam @ApiParam("想定ID") String SmiSig,
            @RequestHeader("X-UserId") String userId
    ) {
        Simulation simulation = simulationService.publishSim(SmiSig, userId);
        return ResponseResult.success(simulation);
    }


    /**
     * 导入想定数据
     *
     * @param file   the file
     * @param userId the user id
     * @return response result
     */
    @PostMapping("inputSimulation")
    @ApiOperation("导入想定数据")
    public ResponseResult inputSimulation(
            @RequestBody @ApiParam("想定文件") MultipartFile file,
            @RequestHeader("X-UserId") String userId
    ) {
        String zipFile = file.getOriginalFilename();

        Path repoPath = Paths.get(directoryUtil.agentDir);
        Path sourceFilePath = repoPath.resolve(zipFile);
        Path destDirectoryPath = repoPath.resolve(zipFile.substring(0, zipFile.lastIndexOf(".")));
        System.out.println("目标路径:" + destDirectoryPath);
        try {
            // 删除本地的文件
            if (sourceFilePath.toFile().exists()) {
                sourceFilePath.toFile().delete();
                exportUtil.deleteFolder(destDirectoryPath.toFile());
            }

            // 使用try-with-resources自动关闭输入流
            try (InputStream inputStream = file.getInputStream()) {
                Files.copy(inputStream, sourceFilePath, StandardCopyOption.REPLACE_EXISTING);
                ZipUtil.unzipWithDirectories(sourceFilePath.toString(), destDirectoryPath.toString());
            } catch (IOException e) {
                // 记录日志
                log.error("Failed to unzip simulation file: {}", zipFile, e);
                return ResponseResult.error("解压zip文件失败：" + e.getMessage());
            }

            try {
                ResponseResult result = simulationService.inputSimulation(destDirectoryPath.toString(), userId);
                return result;
            } catch (IOException e) {
                // 记录日志
                log.error("Failed to import simulation data from: {}", destDirectoryPath, e);
                return ResponseResult.error("导入想定数据失败：" + e.getMessage());
            }
        } finally {
            // 删除本地的文件
            sourceFilePath.toFile().delete();
            exportUtil.deleteFolder(destDirectoryPath.toFile());
        }
    }


    /**
     * 复制想定
     *
     * @param simulationSig the simulationSig
     * @param userId        the user id
     * @return response result
     */
    @PostMapping("copySimulation")
    @ApiOperation("复制想定")
    public ResponseResult copySimulation(
            @RequestParam @ApiParam("想定文件") String simulationSig,
            @RequestHeader("X-UserId") String userId
    ) {
        Simulation simulation = simulationService.copySimulation(simulationSig, userId);
        return ResponseResult.success(simulation);
    }


    /**
     * 判断想定文件是否存在
     *
     * @param fileName the file
     * @return response result
     */
    @PostMapping("existSimulationZip")
    @ApiOperation("判断想定文件是否存在")
    public ResponseResult existSimulationZip(@RequestParam @ApiParam("想定文件") String fileName) {
        //删除本地的文件
        File sourceFile = new File(directoryUtil.agentDir + fileName);
        if (sourceFile.exists()) {
            return ResponseResult.success(true);
        } else {
            return ResponseResult.success(false);
        }
    }


    /**
     * 导出想定数据
     *
     * @param params the params
     * @return response entity
     */
    @PostMapping("exportSimulation")
    @ApiOperation("导出想定数据")
    public ResponseEntity exportSimulation(
            @RequestBody @ApiParam("想定ID列表") ExportSimulationParams params
    ) {
        String agentLocalRepo = directoryUtil.agentDir;
        //将AgentList转换为json文件
        String simulationSig = params.getSimulationSigs();
        String exportType = params.getExportType();
        DateTimeFormatter formatter = DateTimeFormatter.ofPattern("yyyy年MM月dd日HH时mm分ss秒", Locale.CHINA);
        String date = LocalDateTime.now().format(formatter);

        List<ExportSimulation> exportSimulationList = new ArrayList<>();

        Simulation simulation = simulationService.getSimulationById(simulationSig);
        //根据想定获取实例和运行样式
        VersionData version = versionUtil.getVersion();
        String zipName = simulation.getSimulationName() + "-" + version.getVersionNo() + "-" + simulation.getVersion() + "-" + date;
        ExportSimulation exportSimulation = simulationService.getAgentInstAndPattern(simulation,agentLocalRepo, zipName);
        exportSimulationList.add(exportSimulation);

        exportUtil.convertSimulationListToFile(agentLocalRepo,exportSimulationList, zipName, exportType);

        //打包文件
        exportUtil.zipFile(agentLocalRepo,zipName);

        try {
            ResponseEntity responseEntity = exportUtil.export(directoryUtil.agentDir,zipName + ".zip");
            //删除本地的文件
            File file = new File(agentLocalRepo + zipName + ".zip");
            file.delete();
            File file1 = new File(agentLocalRepo + zipName);
            exportUtil.deleteFolder(file1);
            return responseEntity;
        } catch (Exception e) {
            log.error("Failed to export simulation data, zipName={}", zipName, e);
            return ResponseEntity.status(HttpStatus.INTERNAL_SERVER_ERROR).body("导出想定数据失败");
        }
    }


    /**
     * 添加体系推演对象
     *
     * @param simulation the simulation
     * @param userId     the user id
     * @return response result
     */
    @PostMapping("saveSysOfSysStep")
    @ApiOperation("保存推演对象")
    public ResponseResult saveSysOfSysStep(
            @RequestBody @ApiParam(value = "体系推演对象") Simulation simulation,
            @RequestHeader("X-UserId") String userId) {


        //从想定中获取编队信息
        simulation = simulationService.getFormations(simulation, userId);

        doeConfigService.saveOneDoe(simulation.getSimulationSig());

        return ResponseResult.success(simulation);
    }


    /**
     * 选中某一个想定后修改想定是否被选中状态
     *
     * @param SmiSig the smi sig
     * @param userId the user id
     * @return response result
     */
    @PostMapping("selectSim")
    @ApiOperation("选中某一个想定后修改想定是否被选中状态")
    public ResponseResult selectSim(
            @RequestParam @ApiParam("想定ID") String SmiSig,
            @RequestHeader("X-UserId") String userId
    ) {
        simulationService.selectSim(SmiSig, userId);

        return ResponseResult.success("修改成功");
    }


    /**
     * 添加体系推演对象
     *
     * @param simulation the simulation
     * @param userId     the user id
     * @return response result
     */
    @PostMapping("updateSysOfSysStep")
    @ApiOperation("修改推演对象")
    public ResponseResult updateSysOfSysStep(@RequestBody @ApiParam(value = "体系推演对象") Simulation simulation,
                                             @RequestHeader("X-UserId") String userId) {
        boolean access = simulationService.isAccess(simulation.getSimulationSig(), userId);
        if (!access) {
            return ResponseResult.none("您没有操作当前想定的权限");
        }
        //从想定中获取编队信息
        simulation = simulationService.getFormations(simulation, userId);

        simulation = simulationService.saveSimulation(simulation);


        return ResponseResult.success(simulation);
    }

    /**
     * 查询体系推演对象
     *
     * @param pageNum  the page num
     * @param pageSize the page size
     * @param status   the status
     * @param order    the order
     * @param userId   the user id
     * @return all sys of sys step
     */
    @GetMapping("getAllSysOfSysStep")
    @ApiOperation("分页获取所有推演对象")
    public ResponseResult getAllSysOfSysStep(
            @RequestParam(required = true, defaultValue = "1") @ApiParam("当前页") String pageNum,
            @RequestParam(required = true, defaultValue = "10") @ApiParam("每页条数") String pageSize,
            @RequestParam(required = false) @ApiParam("状态") String status,
            @RequestParam(required = false, defaultValue = "asc") @ApiParam("顺序") String order,
            @RequestParam(required = false) @ApiParam("用户名") String findUserId,
            @RequestParam(required = false) @ApiParam("想定名") String simulationName,
            @RequestParam(required = false) @ApiParam("想定类型") Integer simulationTag,
            @RequestParam(required = false) @ApiParam("业务类型") String businessType,
            @RequestHeader("X-UserId") String userId
    ) {
        Page<Simulation> page = simulationService.getAllSimulation(pageNum, pageSize, status, order, userId, findUserId,simulationName,simulationTag,businessType);
        return ResponseResult.success(page);
    }


    /**
     * 查询当前选中的体系推演对象
     *
     * @return all sys of sys step
     */
    @GetMapping("getSelectedSysOfSys")
    @ApiOperation("查询当前选中的体系推演对象")
    public ResponseResult getOpenSysOfSys(
            @RequestHeader("X-UserId") String userId
    ) {
        Simulation simulation = simulationService.getSelectedSysOfSys(userId);
        return ResponseResult.success(simulation);
    }


    /**
     * 修改想定下运行样式
     *
     * @param runningPatternDto the running pattern dto
     * @return response result
     */
    @PostMapping("updateRunPattern")
    @ApiOperation("修改想定下运行样式")
    public ResponseResult updateRunPattern(
            @RequestBody @ApiParam("想定下运行样式对象") RunningPatternDto runningPatternDto,
            @RequestHeader("X-UserId") String userId
    ) {
        String simulationSig = runningPatternDto.getSimulationSig();
        boolean access = simulationService.isAccess(simulationSig, userId);
        if (!access) {
            return ResponseResult.none("您没有操作当前想定的权限");
        }

        //根据id查询体系仿真对象
        Simulation simulation = simulationService.getSimulationById(simulationSig);

        if (simulation == null) {
            return ResponseResult.error("未找到体系仿真对象");
        }

        //获取运行样式
        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();
        if (runningPatterns == null || runningPatterns.size() == 0) {
            runningPatterns = new ArrayList<>();
        }

        RunningPattern runningPattern = new RunningPattern();

        try {
            BeanUtils.copyProperties(runningPattern, runningPatternDto);
        } catch (Exception e) {
            log.error("Failed to copy running pattern properties, simulationSig={}", simulationSig, e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "更新运行样式失败", e);
        }

        runningPatterns.add(runningPattern);


        //修改状态
        simulation.setRunningPatterns(runningPatterns);
        simulation = simulationService.saveSimulation(simulation);

        return ResponseResult.success(simulation);
    }


    /**
     * 根据id查询
     *
     * @param key the key
     * @return simulation by id
     */
    @GetMapping("getSimulationById")
    @ApiOperation("根据id查询")
    public ResponseResult getSimulationById(@RequestParam @ApiParam("体系仿真对象id") String key) {
        //根据id查询体系仿真对象
        Simulation simulation = simulationService.getSimulationById(key);
        return ResponseResult.success(simulation);
    }


    /**
     * 删除想定
     *
     * @param key the key
     * @return response result
     */
    @PostMapping("deleteSimulation")
    @ApiOperation("删除Simulation")
    public ResponseResult deleteSimulation(@RequestParam() @ApiParam("体系仿真对象id") String key,
                                           @RequestHeader("X-UserId") String userId) {

        boolean access = simulationService.isAccess(key, userId);
        if (!access) {
            return ResponseResult.none("您没有操作当前想定的权限");
        }

        Simulation simulation = simulationService.getSimulationById(key);
        if (simulation.getSimulationStatus().equals(SimulationStatus.UNSTART)) {
            simulationService.deleteSimulationById(key);
            return ResponseResult.success("删除成功");
        } else {
            return ResponseResult.error("想定未关闭无法删除，当前想定状态" + simulation.getSimulationStatus());
        }
    }


    /**
     * 删除想定中的实例
     *
     * @param key     the key
     * @param instKey the inst key
     * @return response result
     */
    @PostMapping("deleteInstInSimulation")
    @ApiOperation("删除想定中的实例")
    public ResponseResult deleteInstInSimulation(@RequestParam() @ApiParam("体系仿真对象id") String key,
                                                 @RequestParam @ApiParam("想定中实例id") String instKey,
                                                 @RequestHeader("X-UserId") String userId) {

        boolean access = simulationService.isAccess(key, userId);
        if (!access) {
            return ResponseResult.none("您没有操作当前想定的权限");
        }

        Simulation simulation = simulationService.deleteInstInSimulation(key, instKey);
        return ResponseResult.success(simulation);
    }

    /**
     * 运行想定
     *
     * @param key the key
     * @return response result
     */
    @GetMapping("runSimulation")
    @ApiOperation("运行想定")
    public ResponseResult runSimulation(
            @RequestParam @ApiParam("体系仿真对象的key") String key) {
        List<AgentKeyDto> agentKeyDtos = new ArrayList<AgentKeyDto>();

        //根据id查询体系仿真对象
        Simulation simulation = simulationService.getSimulationById(key);

        //获取运行样式的key
        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();

        if (runningPatterns == null || runningPatterns.size() == 0) {
            return ResponseResult.error("该想定没有运行样式");
        }

        List<AgentInstance> instances = new ArrayList<>();

        for (RunningPattern runningPattern : runningPatterns) {
            instances = new ArrayList<>();
            List<PatternAgentUpdate> patternAgentUpdates = runningPattern.getPatternAgentUpdates();
            if (patternAgentUpdates == null || patternAgentUpdates.size() == 0) {
                return ResponseResult.error("运行样式" + runningPattern.getPatternSigRef() + "没有agentId");
            }
            for (PatternAgentUpdate patternAgentUpdate : patternAgentUpdates) {
                //获取实例id
                String patternAgentInstId = patternAgentUpdate.getPatternAgentInstId();
                if (patternAgentInstId == null) {
                    return ResponseResult.error("没有实例可运行");
                }
                //根据实例id查询实例
                AgentInstance instance = agentInstanceService.getAgentInstById(patternAgentInstId);
                instances.add(instance);
            }

//            System.out.println(instances);

            Map<String, List<AgentInstance>> instanceGroups = instances.stream()
                    .filter(Objects::nonNull) // 过滤掉null对象
                    .collect(Collectors.groupingBy(agentInstance -> {
                        String agentKey = agentInstance.getAgentKey();
                        return agentKey != null ? agentKey : "unknown";
                    }));


            //获取map中所有的key
            Set<String> agentKeys = instanceGroups.keySet();
            //根据运行样式查询Agent
            AgentKeyDto agentKeyDto = new AgentKeyDto(agentKeys, runningPattern.getPatternSigRef());

            agentKeyDtos.add(agentKeyDto);

        }

        return ResponseResult.success(agentKeyDtos);
    }

    /**
     * 根据想定id查询实例
     *
     * @param key     the key
     * @param campSig the camp sig
     * @return instance by s id
     */
    @GetMapping("getInstanceBySId")
    @ApiOperation("根据想定id查询实例")
    public ResponseResult getInstanceBySId(@RequestParam() @ApiParam("体系仿真对象id") String key,
                                           @RequestParam(required = false) @ApiParam("阵营标识") String campSig
    ) {
        if (campSig == null || campSig.equals("")) {
            return ResponseResult.error("阵营标识不能为空");
        }

        return  simulationService.getInstanceBySid(key, campSig);
    }


    /**
     * 根据想定id查询运行样式
     *
     * @param key the key
     * @return instance by s id
     */
    @GetMapping("getRunPatternBySId")
    @ApiOperation("根据想定id查询运行样式")
    public ResponseResult getRunPatternBySId(@RequestParam() @ApiParam("体系仿真对象id") String key
    ) {
        List<AgentRunningPattern> runPatterns = simulationService.getRunPatternBySid(key);
        return ResponseResult.success(runPatterns);
    }


    /**
     * 根据想定id查询实例
     *
     * @param key the key
     * @return instance by s id
     */
    @GetMapping("getDebugInstanceBySId")
    @ApiOperation("根据想定id查询实例（调试接口）")
    public ResponseResult getDebugInstanceBySId(@RequestParam() @ApiParam("体系仿真对象id") String key
    ) {
        Map<String, Agent> debugInstanceBySId = simulationService.getDebugInstanceBySId(key);
        return ResponseResult.success(debugInstanceBySId);
    }


    /**
     * 获取打开的想定下的实例
     *
     * @return instance by s id
     */
    @GetMapping("getOpenSimInstance")
    @ApiOperation("获取打开的想定下的实例")
    public ResponseResult getOpenSimInstance() {
        List<AgentInstanceDto> agentInstanceDtos = simulationService.getOpenSimInstance();
        return ResponseResult.success(agentInstanceDtos);
    }


    /**
     * 根据想定id查询条令
     *
     * @param key the key
     * @return doctrine by s id
     */
    @GetMapping("getDoctrineBySId")
    @ApiOperation("根据想定id查询实例下的条令")
    public ResponseResult getDoctrineBySId(@RequestParam() @ApiParam("体系仿真对象id") String key) {

        List<Doctrine> doctrines = simulationService.getDoctrineBySid(key);

        return ResponseResult.success(doctrines);

    }


    /**
     * *根据想定id和敌我识别码查询实例
     *
     * @param simulationId the simulation id
     * @param iffcode      the iffcode
     * @return instance by s id and iff code
     */
    @GetMapping("getInstanceBySIdAndIffCode")
    @ApiOperation("根据想定id和敌我识别码查询实例")
    public ResponseResult getInstanceBySidAndIffCode(
            @RequestParam() @ApiParam("体系仿真对象id") String simulationId,
            @RequestParam @ApiParam("敌我识别码") String iffcode) {

        //根据id查询体系仿真对象
        Simulation simulation = simulationService.getSimulationById(simulationId);
        //构建返回的列表
        List<AgentInstance> agentInstance = new ArrayList<>();
        try {
            if (simulation != null) {
                List<RunningPattern> runningPatterns = simulation.getRunningPatterns();

                //获取运行样式下的实例
                for (RunningPattern runningPattern : runningPatterns) {
                    List<PatternAgentUpdate> patternAgentUpdates = runningPattern.getPatternAgentUpdates();
                    List<String> instList = patternAgentUpdates.stream()
                            .map(PatternAgentUpdate::getPatternAgentInstId)
                            .collect(Collectors.toList());
                    //先按照一个建制关系返回数据
                    for (String instId : instList) {
                        AgentInstance instance = agentInstanceService.getAgentInstById(instId);

                        if (!instance.getAsmParentPath().contains("/") && instance.getIffcode().equals(iffcode)) {
                            agentInstance.add(instance);
                        }
                    }
                }
            }
        } catch (Exception e) {
            log.error("Failed to get instances by simulationId={} and iffcode={}", simulationId, iffcode, e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "查询实例失败", e);
        }


        return ResponseResult.success(agentInstance);
    }


    /**
     * 添加想定开始判据
     *
     * @param criterionDetailDto the criterion detail dto
     * @return response result
     */
    @PostMapping("saveEnterCriterions")
    @ApiOperation("添加想定开始判据")
    public ResponseResult saveEnterCriterions(@RequestBody @ApiParam("想定开始判断依据") CriterionDetailDto criterionDetailDto) {
        //获取想定
        Simulation simulation = simulationService.getSimulationById(criterionDetailDto.getSimulationSig());

        //获取想定下所有的判定依据
        ScenarioLifecycleCtrl scenarioLifecycleCtrls = simulation.getScenarioLifecycleCtrls();
        if (scenarioLifecycleCtrls == null) {
            scenarioLifecycleCtrls = new ScenarioLifecycleCtrl();
        }

        //获取判定依据
        Criterion criterions = scenarioLifecycleCtrls.getCriterions();
        if (criterions == null) {
            criterions = new Criterion();
        }

        //获取
        List<CriterionDetail> enteringCriterions = criterions.getEnteringCriterions();

        CriterionDetail criteriaDetail = new CriterionDetail();
        BeanUtils.copyProperties(criterionDetailDto, criteriaDetail);

        if (enteringCriterions == null) {
            enteringCriterions = new ArrayList<>();
        }
        enteringCriterions.add(criteriaDetail);

        criterions.setEnteringCriterions(enteringCriterions);

        scenarioLifecycleCtrls.setCriterions(criterions);
        simulation.setScenarioLifecycleCtrls(scenarioLifecycleCtrls);

        simulation = simulationService.saveSimulation(simulation);

        return ResponseResult.success(simulation);
    }


    /**
     * 添加想定开始判据
     *
     * @param criterionDetailDto the criterion detail dto
     * @return response result
     */
    @PostMapping("updateEnterCriterions")
    @ApiOperation("修改想定开始判据")
    public ResponseResult updateEnterCriterions(@RequestBody @ApiParam("想定开始判断依据") CriterionDetailDto criterionDetailDto) {
        Simulation simulation = simulationService.getSimulationById(criterionDetailDto.getSimulationSig());
        if (simulation == null) {
            return ResponseResult.error("Simulation not found");
        }

        ScenarioLifecycleCtrl scenarioLifecycleCtrls = simulation.getScenarioLifecycleCtrls();
        if (scenarioLifecycleCtrls == null) {
            return ResponseResult.error("判定依据为空");
        }

        Criterion criterions = scenarioLifecycleCtrls.getCriterions();
        if (criterions == null) {
            return ResponseResult.error("起始判定依据为空");
        }

        List<CriterionDetail> enteringCriterions = criterions.getEnteringCriterions();

        // 修改 patternWayPoints 下的符合 id = patternWayPoint.getWpsKey 的为最新的
        enteringCriterions.stream()
                .filter(enter -> enter.getCriterionKeyword().equals(criterionDetailDto.getCriterionKeyword()))
                .forEach(enter -> {
                    // 更新该点的属性
                    BeanUtils.copyProperties(criterionDetailDto, enter);
                });

        simulation = simulationService.saveSimulation(simulation);

        return ResponseResult.success(simulation);
    }


    /**
     * 查询想定开始判据
     *
     * @param simulationKey the simulation key
     * @return enter criterions
     */
    @GetMapping("getEnterCriterions")
    @ApiOperation("查询想定开始判据")
    public ResponseResult getEnterCriterions(@RequestParam @ApiParam("想定key") String simulationKey) {
        //获取想定
        Simulation simulation = simulationService.getSimulationById(simulationKey);

        //获取想定下所有的判定依据
        ScenarioLifecycleCtrl scenarioLifecycleCtrls = simulation.getScenarioLifecycleCtrls();
        if (scenarioLifecycleCtrls == null) {
            return ResponseResult.success("判定依据为空");
        }

        //获取判定依据
        Criterion criterions = scenarioLifecycleCtrls.getCriterions();
        if (criterions == null) {
            return ResponseResult.success("判定依据为空");
        }

        //获取
        List<CriterionDetail> enteringCriterions = criterions.getEnteringCriterions();

        return ResponseResult.success(enteringCriterions);
    }

    /**
     * 删除想定开始判据
     *
     * @param simulationKey the simulation key
     * @param criterionKey  the criterion key
     * @return response result
     */
    @PostMapping("deleteEnterCriterions")
    @ApiOperation("删除想定开始判据")
    public ResponseResult deleteEnterCriterions(
            @RequestParam @ApiParam("想定Key") String simulationKey,
            @RequestParam @ApiParam("判定依据Key") String criterionKey) {
        Simulation simulation = simulationService.getSimulationById(simulationKey);
        if (simulation == null) {
            return ResponseResult.error("Simulation not found");
        }

        ScenarioLifecycleCtrl scenarioLifecycleCtrls = simulation.getScenarioLifecycleCtrls();
        if (scenarioLifecycleCtrls == null) {
            return ResponseResult.error("判定依据为空");
        }

        Criterion criterions = scenarioLifecycleCtrls.getCriterions();
        if (criterions == null) {
            return ResponseResult.error("起始判定依据为空");
        }

        List<CriterionDetail> enteringCriterions = criterions.getEnteringCriterions();

        enteringCriterions.removeIf(enter -> enter.getCriterionKeyword().equals(criterionKey));

        simulation = simulationService.saveSimulation(simulation);

        return ResponseResult.success(simulation);
    }


    /**
     * 添加想定终止判据
     *
     * @param criterionDetailDto the criterion detail dto
     * @return response result
     */
    @PostMapping("saveExitCriterions")
    @ApiOperation("添加想定终止判据")
    public ResponseResult saveExitCriterions(@RequestBody @ApiParam("想定开始判断依据") CriterionDetailDto criterionDetailDto) {
        //获取想定
        Simulation simulation = simulationService.getSimulationById(criterionDetailDto.getSimulationSig());

        //获取想定下所有的判定依据
        ScenarioLifecycleCtrl scenarioLifecycleCtrls = simulation.getScenarioLifecycleCtrls();
        if (scenarioLifecycleCtrls == null) {
            scenarioLifecycleCtrls = new ScenarioLifecycleCtrl();

        }

        //获取判定依据
        Criterion criterions = scenarioLifecycleCtrls.getCriterions();
        if (criterions == null) {
            criterions = new Criterion();
        }

        //获取
        List<CriterionDetail> exitCriterions = criterions.getExitingCriterions();

        CriterionDetail criteriaDetail = new CriterionDetail();
        BeanUtils.copyProperties(criterionDetailDto, criteriaDetail);

        if (exitCriterions == null) {
            exitCriterions = new ArrayList<>();
        }
        exitCriterions.add(criteriaDetail);

        criterions.setExitingCriterions(exitCriterions);

        scenarioLifecycleCtrls.setCriterions(criterions);
        simulation.setScenarioLifecycleCtrls(scenarioLifecycleCtrls);

        simulation = simulationService.saveSimulation(simulation);

        return ResponseResult.success(simulation);
    }


    /**
     * 添加想定开始判据
     *
     * @param criterionDetailDto the criterion detail dto
     * @return response result
     */
    @PostMapping("updateExitCriterions")
    @ApiOperation("修改想定结束判据")
    public ResponseResult updateExitCriterions(@RequestBody @ApiParam("想定开始判断依据") CriterionDetailDto criterionDetailDto) {
        Simulation simulation = simulationService.getSimulationById(criterionDetailDto.getSimulationSig());
        if (simulation == null) {
            return ResponseResult.error("Simulation not found");
        }

        ScenarioLifecycleCtrl scenarioLifecycleCtrls = simulation.getScenarioLifecycleCtrls();
        if (scenarioLifecycleCtrls == null) {
            return ResponseResult.error("判定依据为空");
        }

        Criterion criterions = scenarioLifecycleCtrls.getCriterions();
        if (criterions == null) {
            return ResponseResult.error("起始判定依据为空");
        }

        List<CriterionDetail> exitCriterions = criterions.getExitingCriterions();

        // 修改 patternWayPoints 下的符合 id = patternWayPoint.getWpsKey 的为最新的
        exitCriterions.stream()
                .filter(enter -> enter.getCriterionKeyword().equals(criterionDetailDto.getCriterionKeyword()))
                .forEach(enter -> {
                    // 更新该点的属性
                    BeanUtils.copyProperties(criterionDetailDto, enter);
                });

        simulation = simulationService.saveSimulation(simulation);

        return ResponseResult.success(simulation);
    }

    /**
     * 查询想定开始判据
     *
     * @return
     */
    @GetMapping("getExitCriterions")
    @ApiOperation("查询想定终止判据")
    public ResponseResult getExitCriterions(@RequestParam @ApiParam("想定key") String simulationKey) {
        //获取想定
        Simulation simulation = simulationService.getSimulationById(simulationKey);

        //获取想定下所有的判定依据
        ScenarioLifecycleCtrl scenarioLifecycleCtrls = simulation.getScenarioLifecycleCtrls();
        if (scenarioLifecycleCtrls == null) {
            return ResponseResult.success("判定依据为空");
        }

        //获取判定依据
        Criterion criterions = scenarioLifecycleCtrls.getCriterions();
        if (criterions == null) {
            return ResponseResult.success("判定依据为空");
        }

        //获取
        List<CriterionDetail> exitCriterions = criterions.getExitingCriterions();

        return ResponseResult.success(exitCriterions);
    }


    /**
     * 删除想定终止判据
     *
     * @param simulationKey the simulation key
     * @param criterionKey  the criterion key
     * @return response result
     */
    @PostMapping("deleteExitCriterions")
    @ApiOperation("删除想定终止判据")
    public ResponseResult deleteExitCriterions(
            @RequestParam @ApiParam("想定Key") String simulationKey,
            @RequestParam @ApiParam("判定依据Key") String criterionKey) {
        Simulation simulation = simulationService.getSimulationById(simulationKey);
        if (simulation == null) {
            return ResponseResult.error("Simulation not found");
        }

        ScenarioLifecycleCtrl scenarioLifecycleCtrls = simulation.getScenarioLifecycleCtrls();
        if (scenarioLifecycleCtrls == null) {
            return ResponseResult.error("判定依据为空");
        }

        Criterion criterions = scenarioLifecycleCtrls.getCriterions();
        if (criterions == null) {
            return ResponseResult.error("起始判定依据为空");
        }

        List<CriterionDetail> exitCriterions = criterions.getExitingCriterions();

        exitCriterions.removeIf(enter -> enter.getCriterionKeyword().equals(criterionKey));

        simulation = simulationService.saveSimulation(simulation);

        return ResponseResult.success(simulation);
    }


    /**
     * 根据想定Id和实例Id查询编队
     *
     * @param key     the key
     * @param instKey the inst key
     * @return formation by sim and agent id
     */
    @GetMapping("getFormationBySimAndAgentId")
    @ApiOperation("根据想定Id和实例Id查询编队")
    public ResponseResult getFormationBySimAndAgentId(@RequestParam() @ApiParam("体系仿真对象id") String key,
                                                      @RequestParam @ApiParam("想定中实例id") String instKey) {
        //根据id查询体系仿真对象
        Simulation simulation = simulationService.getSimulationById(key);
        List<Formation> formations = simulation.getFormations();
        for (Formation formation : formations) {
            List<FormationMember> formationMembers = formation.getFormationMembers();
            for (FormationMember formationMember : formationMembers) {
                if (formationMember.getAgentId().equals(instKey)) {
                    return ResponseResult.success(formation);
                }

            }
        }
        return ResponseResult.error(null);
    }

    /**
     * 删除想定下的编队
     *
     * @param key         the key
     * @param formationId the formation id
     * @return response result
     */
    @PostMapping("deleteFormationInSim")
    @ApiOperation("删除想定下的编队")
    public ResponseResult deleteFormationInSim(@RequestParam() @ApiParam("体系仿真对象id") String key,
                                               @RequestParam @ApiParam("想定中编队") String formationId) {
        Simulation simulation = simulationService.deleteFormationInSim(key, formationId);

        return ResponseResult.success(simulation);
    }


    /**
     * 删除想定下的编队中的实例
     *
     * @param key         the key
     * @param formationId the formation id
     * @param instKey     the inst key
     * @return response result
     */
    @PostMapping("deleteInstFromFormation")
    @ApiOperation("从想定下某个编队中移除实例")
    public ResponseResult deleteInstFromFormation(@RequestParam() @ApiParam("体系仿真对象id") String key,
                                                  @RequestParam @ApiParam("想定中编队") String formationId,
                                                  @RequestParam @ApiParam("想定中编队中的实例") String instKey) {
        Simulation simulation = simulationService.deleteInstFromFormation(key, formationId, instKey);
        return ResponseResult.success(simulation);
    }


    /**
     * 获取想定中编队中未重复的实例
     *
     * @param simulationId the simulation id
     * @return unrepeated agent inst
     */
    @GetMapping("/getUnrepeatedAgentInst")
    @ApiOperation("获取想定中编队中未重复的实例")
    public ResponseResult getUnrepeatedAgentInst(@RequestParam @ApiParam("想定Id") String simulationId) {
        List<AgentInstance> unrepeatedAgentInst = simulationService.getUnrepeatedAgentInst(simulationId);

        if (unrepeatedAgentInst != null) {
            return ResponseResult.success(unrepeatedAgentInst);
        } else {
            return ResponseResult.error("暂无数据");
        }

    }


    /**
     * 向想定下某个编队中添加实例
     *
     * @param simulationId the simulation id
     * @param formationId  the formation id
     * @return main root in simulation
     */
    @GetMapping("getMainRootInSimulation")
    @ApiOperation("查询想定下某个编队中是否有长机")
    public ResponseResult getMainRootInSimulation(@RequestParam("simulationId") @ApiParam("想定ID") String simulationId,
                                                  @RequestParam("formationId") @ApiParam("编队ID") String formationId) {
        Simulation simulation = simulationService.getSimulationById(simulationId);
        List<Formation> formations = simulation.getFormations();
        for (Formation formation : formations) {
            if (formation.getFormationSig().equals(formationId)) {
                List<FormationMember> formationMembers = formation.getFormationMembers();
                for (FormationMember formationMember : formationMembers) {
                    if (formationMember.isMainRoot()) {
                        return ResponseResult.success(true);
                    }
                }
            }
        }
        return ResponseResult.success(false);
    }


    /**
     * 向想定下某个编队中添加实例
     *
     * @param memberDto the member dto
     * @return response result
     */
    @PostMapping("saveAgentInstToFormation")
    @ApiOperation("向想定下某个编队中添加实例")
    public ResponseResult saveAgentInstToFormation(@RequestBody @ApiParam("编队下的实例成员") FormationMemberDto memberDto) {
        Simulation simulation = simulationService.saveAgentInstToFormation(memberDto);
        return ResponseResult.success(simulation);
    }


    /**
     * 新增想定评估模板
     *
     * @param evalTemplateDto the eval template dto
     * @return response result
     */
    @PostMapping("saveScenarioEval")
    @ApiOperation("新增想定评估模板")
    public ResponseResult saveScenarioEval(@RequestBody @ApiParam("想定评估模板信息") EvalTemplateDto evalTemplateDto) {
        Simulation simulation = simulationService.getSimulationById(evalTemplateDto.getScenarioSig());
        EvalTemplate template = new EvalTemplate();
        BeanUtils.copyProperties(evalTemplateDto, template);
        simulation.setEvalTemplate(template);

        simulation = simulationService.saveSimulation(simulation);
        return ResponseResult.success(simulation);
    }


    /**
     * 新增想定评估模板
     *
     * @param evalTemplateDto the eval template dto
     * @return response result
     */
    @PostMapping("updateScenarioEval")
    @ApiOperation("修改想定评估模板")
    public ResponseResult updateScenarioEval(@RequestBody @ApiParam("想定评估模板信息") EvalTemplateDto evalTemplateDto) {
        Simulation simulation = simulationService.getSimulationById(evalTemplateDto.getScenarioSig());
        EvalTemplate template = new EvalTemplate();
        BeanUtils.copyProperties(evalTemplateDto, template);
        simulation.setEvalTemplate(template);

        simulation = simulationService.saveSimulation(simulation);
        return ResponseResult.success(simulation);
    }

    /**
     * 添加气象模型
     * @param simulationSig
     * @param weatherModel
     * @return
     */
    @PostMapping("saveWeatherModel")
    @ApiOperation("添加气象模型")
    public ResponseResult saveWeatherModel(
            @RequestParam @ApiParam("scenarioSig") String simulationSig,
            @RequestBody @ApiParam("weatherModel") WeatherModel weatherModel) {
        if (weatherModel == null) {
            return ResponseResult.error("Weather model is empty");
        }
        Simulation simulation = simulationService.saveWeatherModel(simulationSig, weatherModel);
        if (simulation == null) {
            return ResponseResult.error("想定或气象模型未找到");
        }
        return ResponseResult.success(simulation);
    }

    /**
     * 修改气象模型
     * @param simulationSig
     * @param weatherModel
     * @return
     */
    @PostMapping("updateWeatherModel")
    @ApiOperation("修改气象模型")
    public ResponseResult updateWeatherModel(
            @RequestParam @ApiParam("scenarioSig") String simulationSig,
            @RequestBody @ApiParam("weatherModel") WeatherModel weatherModel) {
        if (weatherModel == null) {
            return ResponseResult.error("Weather model is empty");
        }
        Simulation simulation = simulationService.updateWeatherModel(simulationSig, weatherModel);
        if (simulation == null) {
            return ResponseResult.error("想定或气象模型未找到");
        }
        return ResponseResult.success(simulation);
    }

    /**
     *  删除气象模型
     * @param simulationSig
     * @param weatherModelSig
     * @return
     */
    @PostMapping("deleteWeatherModel")
    @ApiOperation("删除气象模型")
    public ResponseResult deleteWeatherModel(
            @RequestParam @ApiParam("scenarioSig") String simulationSig,
            @RequestParam @ApiParam("weatherModelSig") String weatherModelSig) {
        Simulation simulation = simulationService.deleteWeatherModel(simulationSig, weatherModelSig);
        if (simulation == null) {
            return ResponseResult.error("想定或气象模型未找到");
        }
        return ResponseResult.success(simulation);
    }

    @GetMapping("getScenarioEval")
    @ApiOperation("Get scenario eval")
    public ResponseResult getScenarioEval(@RequestParam @ApiParam("想定标识") String scenarioSig) {
        Simulation simulation = simulationService.getSimulationById(scenarioSig);
        return ResponseResult.success(simulation.getEvalTemplate());
    }


    /**
     * 查询租户所对应的想定
     *
     * @param tenantIds the tenant ids
     * @return response result
     */
    @GetMapping("findSimulationByTenantId")
    @ApiOperation("查询租户所对应的想定")
    public ResponseResult findSimulationByTenantId(@RequestBody @ApiParam("租户Id") List<String> tenantIds) {
        List<TenantSimulation> tenantSimulations = simulationService.getTenantAgentByTenantId(tenantIds);
        return ResponseResult.success(tenantSimulations);
    }


    @PostMapping("removeTempRunPattern")
    @ApiOperation("删除临时运行样式")
    public ResponseResult removeTempRunPattern(@RequestParam @ApiParam("想定id") String simulationSig) {
        CommonUtil.tempRunPattern.remove(simulationSig);
        return ResponseResult.success("移除成功");
    }







    /**
     * 想定/体系推演对象下新增建筑
     */
    @PostMapping("saveSimulationBuild")
    @ApiOperation("想定/体系推演对象下新增建筑")
    public ResponseResult saveSimulationBuild(
            @RequestParam @ApiParam("想定Key") String simulationSig,
            @RequestParam @ApiParam("建筑ID") String  buildSig,
            @RequestHeader("X-UserId") String userId) {
        return simulationService.saveSimulationBuild(simulationSig, buildSig, userId);
    }

    /**
     * 想定/体系推演对象下更新建筑
     */
    @PostMapping("updateSimulationBuild")
    @ApiOperation("想定/体系推演对象下更新建筑")
    public ResponseResult updateSimulationBuild(
            @RequestParam @ApiParam("想定Key") String simulationSig,
            @RequestBody @ApiParam("建筑对象") BuildAgent build,
            @RequestHeader("X-UserId") String userId) {
        return simulationService.updateSimulationBuild(simulationSig, build, userId);
    }



    /**
     * 想定/体系推演对象下删除建筑
     */
    @PostMapping("deleteSimulationBuild")
    @ApiOperation("想定/体系推演对象下删除建筑")
    public ResponseResult deleteSimulationBuild(
            @RequestParam @ApiParam("想定Key") String simulationSig,
            @RequestParam @ApiParam("建筑id") String buildId,
            @RequestHeader("X-UserId") String userId) {
        return simulationService.deleteSimulationBuild(simulationSig, buildId, userId);
    }

    /**
     * 查询想定/体系推演对象下建筑
     */
    @GetMapping("getSimulationBuildById")
    @ApiOperation("查询想定/体系推演对象下建筑")
    public ResponseResult getSimulationBuildById(
            @RequestParam @ApiParam("想定Key") String simulationSig,
            @RequestParam @ApiParam("建筑id") String buildId) {
        return simulationService.getSimulationBuildById(simulationSig, buildId);
    }

    /**
     * 查询想定/体系推演对象下建筑列表
     */
    @GetMapping("getAllSimulationBuild")
    @ApiOperation("查询想定/体系推演对象下建筑列表")
    public ResponseResult getAllSimulationBuild(
            @RequestParam @ApiParam("想定Key") String simulationSig) {
        return simulationService.getAllSimulationBuild(simulationSig);
    }

    @PostMapping("saveSimulationElevationAsset")
    @ApiOperation("向想定添加已有高程资产")
    public ResponseResult saveSimulationElevationAsset(
            @RequestParam @ApiParam("想定ID") String simulationSig,
            @RequestParam @ApiParam("高程资产ID") String elevationSig,
            @RequestHeader("X-UserId") String userId) {
        return simulationService.saveSimulationElevationAsset(simulationSig, elevationSig, userId);
    }

    @PostMapping("deleteSimulationElevationAsset")
    @ApiOperation("从想定移除高程资产")
    public ResponseResult deleteSimulationElevationAsset(
            @RequestParam @ApiParam("想定ID") String simulationSig,
            @RequestParam @ApiParam("高程资产ID") String elevationSig,
            @RequestHeader("X-UserId") String userId) {
        return simulationService.deleteSimulationElevationAsset(simulationSig, elevationSig, userId);
    }

    @GetMapping("getAllSimulationElevationAsset")
    @ApiOperation("查询想定中的全部高程资产")
    public ResponseResult getAllSimulationElevationAsset(
            @RequestParam @ApiParam("想定ID") String simulationSig) {
        return simulationService.getAllSimulationElevationAsset(simulationSig);
    }

}






