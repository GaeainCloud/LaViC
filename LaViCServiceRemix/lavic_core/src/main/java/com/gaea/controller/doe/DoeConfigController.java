package com.gaea.controller.doe;

import cn.hutool.core.date.DateUtil;
import com.gaea.cmo.pojo.SimulationStatus;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.doe.dto.CtrlParam;
import com.gaea.doe.dto.InputVarSelectionDto;
import com.gaea.doe.dto.StartParam;
import com.gaea.doe.dto.StopParam;
import com.gaea.doe.pojo.*;
import com.gaea.service.doe.DoeConfigService;
import com.gaea.service.doe.DoeResultService;
import com.gaea.simulation.dto.CriterionDetailDto;
import com.gaea.simulation.pojo.Criterion;
import com.gaea.simulation.pojo.CriterionDetail;
import com.gaea.simulation.pojo.ScenarioLifecycleCtrl;
import com.gaea.simulation.pojo.Simulation;
import com.gaea.util.*;
import com.gaea.util.doe.ExperimentDesignUtil;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.BeanUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.http.ResponseEntity;
import org.springframework.web.bind.annotation.*;
import org.springframework.web.multipart.MultipartFile;
import org.springframework.web.servlet.mvc.method.annotation.SseEmitter;

import java.util.ArrayList;
import java.util.Date;
import java.util.List;
import java.util.Optional;
import java.util.stream.Collectors;
import java.util.stream.Stream;

/**
 * @Description: Doe实验设计配置控制器：该类负责Doe生成以及操作
 * @Author: lrr
 * @Date: 2023 /8/16 10:10
 */
@RestController
@Api(description = "实验设计配置", tags = "实验设计配置")
public class DoeConfigController {
    @Autowired
    private DoeConfigService doeConfigService;
    @Autowired
    private DoeResultService doeResultService;
    @Autowired
    private ExperimentDesignUtil experimentDesignUtil;
    @Autowired
    private CommonUtil gaeactorUtil;
    @Autowired
    private ExportUtil exportUtil;
    @Autowired
    private DirectoryUtil directoryUtil;


    /**
     * 导出DoE数据
     *
     * @param doeSig the doe sig
     * @return response entity
     */
    @GetMapping("/exportDoE")
    @ApiOperation("导出DoE数据")
    public ResponseEntity exportDoE(@RequestParam @ApiParam("DoeId") String doeSig) {
        DoEConfig doe = doeConfigService.getDoeById(doeSig);

        //将AgentList转换为json文件
        String date = DateUtil.format(new Date(), "yyyyMMddHHmmss");
        ResponseEntity responseEntity = exportUtil.convertDoEToFile(directoryUtil.doeDir,doe, date);
        return responseEntity;
    }


    /**
     * 导入DoE
     *
     * @param file   the file
     * @param userId the user id
     * @return response result
     */
    @PostMapping("inputDoE")
    @ApiOperation("导入DoE")
    public ResponseResult inputDoE(@RequestBody @ApiParam("json文件") MultipartFile file,
                                   @RequestHeader("X-UserId") String userId) {
        ResponseResult result = doeConfigService.inputDoE(file, userId);
        return result;

    }

    /**
     * 判断DoE是否已存在
     *
     * @param file
     * @return
     */
    @PostMapping("isDoeExist")
    @ApiOperation("判断DoE是否已存在")
    public ResponseResult isDoeExist(@RequestBody @ApiParam("json文件") MultipartFile file) {
        ResponseResult result = doeConfigService.isDoeExist(file);
        return result;
    }


    /**
     * 检查导入的DoE数据
     *
     * @param file   the file
     * @param userId the user id
     * @return response result
     */
    @PostMapping("checkInputDoEData")
    @ApiOperation("检查导入的DoE数据")
    public ResponseResult checkInputDoEData(@RequestBody @ApiParam("json文件") MultipartFile file,
                                            @RequestHeader("X-UserId") String userId) {
        ResponseResult result = doeConfigService.checkInputDoeData(file, userId);
        return result;
    }


    /**
     * 想定发布下DoE发布
     *
     * @param simulation the simulation
     * @return the response result
     */
    @PostMapping("publishDoe")
    public ResponseResult publishDoe(Simulation simulation) {
        ResponseResult result = doeConfigService.publishDoe(simulation);
        return result;
    }


    /**
     * 添加实验设计配置
     *
     * @param doeConfig the doe config
     * @param userId    the user id
     * @return response result
     */
    @PostMapping("saveDoe")
    @ApiOperation("添加实验设计配置信息")
    public ResponseResult saveDoe(
            @RequestBody @ApiParam("实验设计配置对象") DoEConfig doeConfig,
            @RequestHeader("X-UserId") String userId
    ) {
        ResponseResult result = doeConfigService.saveDoe(doeConfig, userId);
        return result;
    }


    /**
     * 添加一个实验设计配置信息
     *
     * @param simulationId the simulation id
     * @return response result
     */
    @PostMapping("saveOneDoe")
    @ApiOperation("添加一个实验设计配置信息，单个运行")
    public ResponseResult saveOneDoe(
            @RequestBody @ApiParam("想定id") String simulationId
    ) {
        DoEConfig doeConfig = doeConfigService.saveOneDoe(simulationId);

        if (doeConfig == null) {
            return ResponseResult.none("添加失败");
        } else {
            return ResponseResult.success(doeConfig);
        }
    }

    /**
     * 分页查询所有的实验设计配置
     *
     * @param pageNum  the page num
     * @param pageSize the page size
     * @param userId   the user id
     * @return all doe config
     */
    @GetMapping("getAllDoeConfig")
    @ApiOperation("查询所有的实验设计配置信息")
    public ResponseResult getAllDoeConfig(
            @RequestParam(required = true, defaultValue = "1") @ApiParam("当前页") String pageNum,
            @RequestParam(required = true, defaultValue = "10") @ApiParam("每页条数") String pageSize,
            @RequestHeader("X-UserId") String userId
    ) {
        Page<DoEConfig> page = doeConfigService.getAllDoe(pageNum, pageSize, userId);
        return ResponseResult.success(page);
    }


    /**
     * 根据id查询实验设计配置
     *
     * @param doeSig the doe sig
     * @return doe by id
     */
    @GetMapping("getDoeById")
    @ApiOperation("根据id查询实验设计配置信息")
    public ResponseResult getDoeById(
            @RequestParam @ApiParam("实验设计配置id") String doeSig
    ) {
        DoEConfig doEConfig = doeConfigService.getDoeById(doeSig);

        return ResponseResult.success(doEConfig);
    }


    /**
     * 修改实验设计配置
     *
     * @param doEConfig the do e config
     * @param userId    the user id
     * @return response result
     */
    @PostMapping("updateDoe")
    @ApiOperation("修改实验设计配置信息")
    public ResponseResult updateDoe(
            @RequestBody @ApiParam("实验设计配置对象") DoEConfig doEConfig,
            @RequestHeader("X-UserId") String userId
    ) {

        DoEConfig doe = doeConfigService.getDoeById(doEConfig.getDoeConfigSig());
        doEConfig = doeConfigService.saveDoeLifeCycle(doEConfig, userId);
        return ResponseResult.success(doEConfig);
    }


    /**
     * 删除实验设计
     *
     * @param doeSig the doe sig
     * @return response result
     */
    @PostMapping("deleteDoe")
    @ApiOperation("删除Doe")
    public ResponseResult deleteDoe(@RequestParam @ApiParam("实验设计配置id") String doeSig) {
        DoEConfig doe = doeConfigService.getDoeById(doeSig);
        if (doe.getDoeStatus().equals(SimulationStatus.RUNNING)) {
            return ResponseResult.error("doe在运行，不能修改");
        }
        if(doe.getIsSingleton()){
            return ResponseResult.error("想定自带的Doe不能删除");
        }

        List<DoeResult> instances = doeResultService.getAllDoeResultByConfig(doeSig);
        doeConfigService.deleteDoeById(doeSig);
        List<String> doeInstSiglist = instances.stream()
                .map(DoeResult::getDoeResultSignature)
                .collect(Collectors.toList());
        doeResultService.deleteBatch(doeInstSiglist);
        return ResponseResult.success("删除成功");
    }


    /**
     * 根据想定删除实验设计
     *
     * @param simulationKey the simulation key
     * @return response result
     */
    @PostMapping("deleteDoeBySimulationId")
    @ApiOperation("根据想定删除实验设计")
    public ResponseResult deleteDoeBySimulationId(@RequestParam @ApiParam("实验设计配置id") String simulationKey) {
        List<DoEConfig> does = doeConfigService.getAllDoeBySimulationId(simulationKey);


        for (DoEConfig doeConfig : does) {

            String doeSig = doeConfig.getDoeConfigSig();
            List<DoeResult> instances = doeResultService.getAllDoeResultByConfig(doeSig);

            doeConfigService.deleteDoeById(doeSig);
            List<String> doeInstSiglist = instances.stream()
                    .map(DoeResult::getDoeResultSignature)
                    .collect(Collectors.toList());
            doeResultService.deleteBatch(doeInstSiglist);
        }


        return ResponseResult.success("删除失败");
    }

    /********************************根据只能提参数类型和实例id获取信息*****************************************/


    /********************************输入参数*****************************************/
    /**
     * 添加输入参数
     *
     * @param inputVarSelectionDto the input var selection dto
     * @param userId               the user id
     * @return response result
     */
    @PostMapping("saveInputParam")
    @ApiOperation("添加实验设计输入参数信息")
    public ResponseResult saveInputVar(
            @RequestBody @ApiParam("输入参数对象") InputVarSelectionDto inputVarSelectionDto,
            @RequestHeader("X-UserId") String userId
    ) {
        DoEConfig doe = doeConfigService.getDoeById(inputVarSelectionDto.getDoeSig());


        if (doe == null) {
            return ResponseResult.none("实验设计不存在");
        }


        DoEConfig doEConfig = doeConfigService.saveInputVar(inputVarSelectionDto, userId);

        if (doEConfig == null) {
            return ResponseResult.none("添加失败");
        } else {
            return ResponseResult.success(doEConfig);
        }
    }


    /**
     * 修改输入参数
     *
     * @param inputVarSelectionDto the input var selection dto
     * @param userId               the user id
     * @return response result
     */
    @PostMapping("updateInputVar")
    @ApiOperation("修改实验设计输入参数信息")
    public ResponseResult updateInputVar(
            @RequestBody @ApiParam("输入参数对象") InputVarSelectionDto inputVarSelectionDto,
            @RequestHeader("X-UserId") String userId

    ) {
        DoEConfig doe = doeConfigService.getDoeById(inputVarSelectionDto.getDoeSig());


        if (doe == null) {
            return ResponseResult.none("实验设计不存在");
        }


        //获取doe中的参数选择
        List<VarSelection> varSelections = doe.getVarSelections();

        varSelections.stream()
                .filter(varSelection -> varSelection.getAgentId().equals(inputVarSelectionDto.getAgentId()))
                .findFirst()
                .ifPresent(varSelection -> {
                    varSelection.getInputVarSelections().stream()
                            .filter(inputVar -> inputVar.getVarSelectionSig().equals(inputVarSelectionDto.getVarSelectionSig()))
                            .findFirst()
                            .ifPresent(inputVar -> BeanUtils.copyProperties(inputVarSelectionDto, inputVar));
                });


        doe.setVarSelections(varSelections);

        DoEConfig doEConfig = doeConfigService.saveDoeLifeCycle(doe, userId);

        //清空该配置下的所有运行
        doeResultService.deleteDoeResultByConfig(inputVarSelectionDto.getDoeSig());

        //生成实验设计方案
        Optional<VarSelection> first = varSelections.stream()
                .filter(varSelection -> varSelection.getAgentId().equals(inputVarSelectionDto.getAgentId()))
                .findFirst();

        if (first.isPresent()) {
            VarSelection varSelection = first.get();
            List<InputVarSelection> inputVarSelections = varSelection.getInputVarSelections();
            List<ExperimentDesignUtil.Experiment> experiments = experimentDesignUtil.twoLevelKFactorMethod(inputVarSelections.size());

            //生成运行实例并储存
            for (int i = 0; i < experiments.size(); i++) {
                ExperimentDesignUtil.Experiment experiment = experiments.get(i);
                String[] split = experiment.toString().split(",");
//                System.out.println("算法结果" + split);
                //根据算法结果生成实验设计
                DoeResult doeResult = new DoeResult();
                for (int j = 0; j < split.length; j++) {
                    doeResult.setAttachedDoEConfigSig(inputVarSelectionDto.getDoeSig());
                    //获取参数列表
                    List<VarSample> samples = new ArrayList<VarSample>();
                    for (InputVarSelection inputVarSelection : inputVarSelections) {
                        VarSample sample = new VarSample();
                        Integer value = Integer.valueOf(split[j].trim());
                        sample.setVarSelectionSig(inputVarSelection.getVarSelectionSig());
                        List<String> varValues = new ArrayList<>();
                        if (value > 0) {
                            varValues.add(inputVarSelection.getSamplingTop().toString());

                        } else {
                            varValues.add(inputVarSelection.getSamplingBottom().toString());
                        }
                        sample.setVarSampleValue(varValues);
                        samples.add(sample);
                    }
                    doeResult.setVarSamples(samples);
                }
                doeResultService.saveDoeResult(doeResult);
            }
        }

        if (doEConfig == null) {
            return ResponseResult.none("添加失败");
        } else {
            return ResponseResult.success(doEConfig);
        }
    }


    /**
     * 修改输入参数
     *
     * @param doeSig      the doe sig
     * @param agentId     the agent id
     * @param inputVarSig the input var sig
     * @param userId      the user id
     * @return response result
     */
    @PostMapping("deleteInputVar")
    @ApiOperation("删除实验设计输入参数信息")
    public ResponseResult deleteInputVar(
            @RequestParam @ApiParam("实验设计id") String doeSig,
            @RequestParam @ApiParam("实例id") String agentId,
            @RequestParam @ApiParam("参数id") String inputVarSig,
            @RequestHeader("X-UserId") String userId
    ) {
        DoEConfig doe = doeConfigService.getDoeById(doeSig);


        if (doe == null) {
            return ResponseResult.none("实验设计不存在");
        }


        //获取doe中的参数选择
        List<VarSelection> varSelections = doe.getVarSelections();


        varSelections.stream()
                .filter(varSelection -> varSelection.getAgentId().equals(agentId))
                .findFirst()
                .ifPresent(varSelection -> {
                    varSelection.setInputVarSelections(varSelection.getInputVarSelections().stream()
                            .filter(inputVar -> !inputVar.getVarSelectionSig().equals(inputVarSig))
                            .collect(Collectors.toList()));
                });

        doe.setVarSelections(varSelections);

        DoEConfig doEConfig = doeConfigService.saveDoeLifeCycle(doe, userId);

        if (doEConfig == null) {
            return ResponseResult.none("删除失败");
        } else {
            return ResponseResult.success(doEConfig);
        }
    }


    /**
     * 查询一个输入参数
     *
     * @param doeSig      the doe sig
     * @param agentId     the agent id
     * @param inputVarSig the input var sig
     * @return input var by id
     */
    @PostMapping("getInputVarById")
    @ApiOperation("查询一个输入参数")
    public ResponseResult getInputVarById(
            @RequestParam @ApiParam("实验设计id") String doeSig,
            @RequestParam @ApiParam("实例id") String agentId,
            @RequestParam @ApiParam("参数id") String inputVarSig
    ) {
        DoEConfig doe = doeConfigService.getDoeById(doeSig);

        //获取doe中的参数选择
        List<VarSelection> varSelections = doe.getVarSelections();


        return varSelections.stream()
                .filter(varSelection -> varSelection.getAgentId().equals(agentId))
                .flatMap(varSelection -> {
                    List<InputVarSelection> inputVarSelections = varSelection.getInputVarSelections();
                    return (inputVarSelections == null) ? Stream.empty() : inputVarSelections.stream();
                })
                .filter(inputVar -> inputVar.getVarSelectionSig().equals(inputVarSig))
                .findFirst()
                .map(ResponseResult::success)
                .orElseGet(() -> ResponseResult.none("查询失败"));
    }


    /**
     * 查询一个任务路径输入参数
     *
     * @param doeSig  the doe sig
     * @param agentId the agent id
     * @return wpk index
     */
    @GetMapping("getWpkIndex")
    @ApiOperation("查询一个任务路径输入参数")
    public ResponseResult getWpkIndex(
            @RequestParam @ApiParam("实验设计id") String doeSig,
            @RequestParam @ApiParam("实例id") String agentId
    ) {
        DoEConfig doe = doeConfigService.getDoeById(doeSig);

        if (doe == null) {
            return ResponseResult.none("实验设计配置不存在");
        }

        //获取doe中的参数选择
        List<VarSelection> varSelections = doe.getVarSelections();

        return varSelections.stream()
                .filter(varSelection -> varSelection.getAgentId().equals(agentId))
                .flatMap(varSelection -> {
                    List<InputVarSelection> inputVarSelections = varSelection.getInputVarSelections();
                    return (inputVarSelections == null) ? Stream.empty() : inputVarSelections.stream();
                })
                .filter(inputVar -> inputVar.getAgentVarType().equals("AgentWpkIndex"))
                .findFirst()
                .map(ResponseResult::success)
                .orElseGet(() -> ResponseResult.none("查询失败"));
    }


    /**
     * 查询输入参数
     *
     * @param doeSig  the doe sig
     * @param agentId the agent id
     * @return input var
     */
    @PostMapping("getInputVar")
    @ApiOperation("查询实验设计输入参数信息")
    public ResponseResult getInputVar(
            @RequestParam @ApiParam("实验设计id") String doeSig,
            @RequestParam @ApiParam("实例id") String agentId
    ) {
        DoEConfig doe = doeConfigService.getDoeById(doeSig);

        //获取doe中的参数选择
        List<VarSelection> varSelections = doe.getVarSelections();

        if (varSelections == null) {
            return ResponseResult.none("参数为空");
        }


        for (VarSelection varSelection : varSelections) {
            if (varSelection.getAgentId().equals(agentId)) {
                List<InputVarSelection> inputVarSelections = varSelection.getInputVarSelections();
                // Remove elements with agentVarType == "AgentWpkIndex" using Stream
                inputVarSelections = inputVarSelections.stream()
                        .filter(selection -> !"AgentWpkIndex".equals(selection.getAgentVarType()))
                        .collect(Collectors.toList());
                return ResponseResult.success(inputVarSelections);
            }
        }
        return ResponseResult.none("查询失败");
    }


    /*************************************输出参数**********************************************/

    /**
     * 添加输入参数
     *
     * @param outputVarSelectionDto the output var selection dto
     * @param userId                the user id
     * @return response result
     */
    @PostMapping("saveOutputParam")
    @ApiOperation("添加实验设计输出参数信息")
    public ResponseResult saveOutputParam(
            @RequestBody @ApiParam("输出参数对象") InputVarSelectionDto outputVarSelectionDto,
            @RequestHeader("X-UserId") String userId
    ) {
        DoEConfig doe = doeConfigService.getDoeById(outputVarSelectionDto.getDoeSig());

        if (doe == null) {
            return ResponseResult.none("实验设计不存在");
        }


        //获取doe中的参数选择
        List<VarSelection> varSelections = doe.getVarSelections();

        if (varSelections == null) {
            varSelections = new ArrayList<>();
        }

        final List<VarSelection> finalVarSelections = varSelections;

        VarSelection varSe = finalVarSelections.stream()
                .filter(v -> v.getAgentId().equals(outputVarSelectionDto.getAgentId()))
                .findFirst()
                .orElseGet(() -> {
                    VarSelection newVarSelection = new VarSelection();
                    newVarSelection.setAgentId(outputVarSelectionDto.getAgentId());
                    finalVarSelections.add(newVarSelection);
                    return newVarSelection;
                });

        List<OutputVarSelection> outputVarSelections = varSe.getOutputVarSelections();
        if (outputVarSelections == null) {
            outputVarSelections = new ArrayList<>();
            varSe.setOutputVarSelections(outputVarSelections);
        }


        OutputVarSelection outputVarSelection = new OutputVarSelection();
        BeanUtils.copyProperties(outputVarSelectionDto, outputVarSelection);
        outputVarSelections.add(outputVarSelection);

        varSe.setOutputVarSelections(outputVarSelections);

        doe.setVarSelections(varSelections);

        DoEConfig doEConfig = doeConfigService.saveDoeLifeCycle(doe, userId);

        if (doEConfig == null) {
            return ResponseResult.none("添加失败");
        } else {
            return ResponseResult.success(doEConfig);
        }
    }


    /**
     * 修改输出参数
     *
     * @param outputVarSelectionDto the output var selection dto
     * @param userId                the user id
     * @return response result
     */
    @PostMapping("updateOutputVar")
    @ApiOperation("修改实验设计输出参数信息")
    public ResponseResult updateOutputVar(
            @RequestBody @ApiParam("输出参数对象") InputVarSelectionDto outputVarSelectionDto,
            @RequestHeader("X-UserId") String userId
    ) {
        DoEConfig doe = doeConfigService.getDoeById(outputVarSelectionDto.getDoeSig());
        if (doe == null) {
            return ResponseResult.none("实验设计不存在");
        }


        //获取doe中的参数选择
        List<VarSelection> varSelections = doe.getVarSelections();


        varSelections.stream()
                .filter(varSelection -> varSelection.getAgentId().equals(outputVarSelectionDto.getAgentId()))
                .findFirst()
                .ifPresent(varSelection -> {
                    varSelection.getOutputVarSelections().stream()
                            .filter(outPutVar -> outPutVar.getVarSelectionSig().equals(outputVarSelectionDto.getVarSelectionSig()))
                            .findFirst()
                            .ifPresent(outPutVar -> BeanUtils.copyProperties(outputVarSelectionDto, outPutVar));
                });

        doe.setVarSelections(varSelections);

        DoEConfig doEConfig = doeConfigService.saveDoeLifeCycle(doe, userId);

        if (doEConfig == null) {
            return ResponseResult.none("添加失败");
        } else {
            return ResponseResult.success(doEConfig);
        }
    }


    /**
     * 修改输入参数
     *
     * @param doeSig       the doe sig
     * @param agentId      the agent id
     * @param outputVarSig the output var sig
     * @param userId       the user id
     * @return response result
     */
    @PostMapping("deleteOutputVar")
    @ApiOperation("删除实验设计输出参数信息")
    public ResponseResult deleteOutputVar(
            @RequestParam @ApiParam("实验设计id") String doeSig,
            @RequestParam @ApiParam("实例id") String agentId,
            @RequestParam @ApiParam("参数id") String outputVarSig,
            @RequestParam @ApiParam("用户id") String userId
    ) {
        DoEConfig doe = doeConfigService.getDoeById(doeSig);
        if (doe == null) {
            return ResponseResult.none("实验设计不存在");
        }


        //获取doe中的参数选择
        List<VarSelection> varSelections = doe.getVarSelections();

        varSelections.stream()
                .filter(varSelection -> varSelection.getAgentId().equals(agentId))
                .findFirst()
                .ifPresent(varSelection -> {
                    varSelection.setOutputVarSelections(varSelection.getOutputVarSelections().stream()
                            .filter(outputVar -> !outputVar.getVarSelectionSig().equals(outputVarSig))
                            .collect(Collectors.toList()));
                });


        doe.setVarSelections(varSelections);

        DoEConfig doEConfig = doeConfigService.saveDoeLifeCycle(doe, userId);

        if (doEConfig == null) {
            return ResponseResult.none("删除失败");
        } else {
            return ResponseResult.success(doEConfig);
        }
    }


    /**
     * 查询一个输入参数
     *
     * @param doeSig       the doe sig
     * @param agentId      the agent id
     * @param outputVarSig the output var sig
     * @return output var by id
     */
    @PostMapping("getOutputVarById")
    @ApiOperation("查询一个输入参数")
    public ResponseResult getOutputVarById(
            @RequestParam @ApiParam("实验设计id") String doeSig,
            @RequestParam @ApiParam("实例id") String agentId,
            @RequestParam @ApiParam("参数id") String outputVarSig
    ) {
        DoEConfig doe = doeConfigService.getDoeById(doeSig);

        //获取doe中的参数选择
        List<VarSelection> varSelections = doe.getVarSelections();

        return varSelections.stream()
                .filter(varSelection -> varSelection.getAgentId().equals(agentId))
                .flatMap(varSelection -> {
                    List<OutputVarSelection> outputVarSelections = varSelection.getOutputVarSelections();
                    return (outputVarSelections == null) ? Stream.empty() : outputVarSelections.stream();
                })
                .filter(outputVar -> outputVar.getVarSelectionSig().equals(outputVarSig))
                .findFirst()
                .map(ResponseResult::success)
                .orElseGet(() -> ResponseResult.none("查询失败"));
    }


    /**
     * 查询输出参数
     *
     * @param doeSig  the doe sig
     * @param agentId the agent id
     * @return output var
     */
    @PostMapping("getOutputVar")
    @ApiOperation("查询实验设计输出参数信息")
    public ResponseResult getOutputVar(
            @RequestParam @ApiParam("实验设计id") String doeSig,
            @RequestParam @ApiParam("实例id") String agentId
    ) {
        DoEConfig doe = doeConfigService.getDoeById(doeSig);

        //获取doe中的参数选择
        List<VarSelection> varSelections = doe.getVarSelections();


        for (VarSelection varSelection : varSelections) {
            if (varSelection.getAgentId().equals(agentId)) {
                List<OutputVarSelection> outputVarSelections = varSelection.getOutputVarSelections();
                return ResponseResult.success(outputVarSelections);
            }
        }
        return ResponseResult.none("查询失败");
    }


    /*************************************开始判据**********************************************/

    /**
     * 添加实验设计配置开始判据
     *
     * @param criterionDetailDto the criterion detail dto
     * @param userId             the user id
     * @return response result
     */
    @PostMapping("saveEnterDoe")
    @ApiOperation("添加实验设计配置开始判据")
    public ResponseResult saveEnterDoe(
            @RequestBody @ApiParam("实验设计配置开始判断依据") CriterionDetailDto criterionDetailDto,
            @RequestHeader("X-UserId") String userId) {
        //获取实验设计配置
        DoEConfig doe = doeConfigService.getDoeById(criterionDetailDto.getDoeConfigSig());

        //获取想定下所有的判定依据
        ScenarioLifecycleCtrl scenarioLifecycleCtrls = doe.getScenarioLifecycleCtrls();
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
        doe.setScenarioLifecycleCtrls(scenarioLifecycleCtrls);

        doe = doeConfigService.saveDoeLifeCycle(doe, userId);

        return ResponseResult.success(doe);
    }


    /**
     * 添加实验设计配置开始判据
     *
     * @param criterionDetailDto the criterion detail dto
     * @param userId             the user id
     * @return response result
     */
    @PostMapping("updateEnterDoe")
    @ApiOperation("修改实验设计配置开始判据")
    public ResponseResult updateEnterDoe(@RequestBody @ApiParam("实验设计配置开始判断依据") CriterionDetailDto criterionDetailDto,
                                         @RequestHeader("X-UserId") String userId) {
        //获取实验设计配置
        DoEConfig doe = doeConfigService.getDoeById(criterionDetailDto.getDoeConfigSig());
        if (doe == null) {
            return ResponseResult.error("Simulation not found");
        }

        ScenarioLifecycleCtrl scenarioLifecycleCtrls = doe.getScenarioLifecycleCtrls();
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


        doe = doeConfigService.saveDoeLifeCycle(doe, userId);

        return ResponseResult.success(doe);
    }


    /**
     * 查询实验设计配置开始判据
     *
     * @param doeSig the doe sig
     * @return enter doe
     */
    @GetMapping("getEnterDoe")
    @ApiOperation("查询实验设计配置开始判据")
    public ResponseResult getEnterDoe(@RequestParam @ApiParam("实验设计判定Key") String doeSig) {
        //获取实验设计配置
        DoEConfig doe = doeConfigService.getDoeById(doeSig);

        //获取想定下所有的判定依据
        ScenarioLifecycleCtrl scenarioLifecycleCtrls = doe.getScenarioLifecycleCtrls();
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
     * 删除实验设计配置开始判据
     *
     * @param doeSig       the doe sig
     * @param criterionKey the criterion key
     * @param userId       the user id
     * @return response result
     */
    @PostMapping("deleteEnterDoe")
    @ApiOperation("删除实验设计配置开始判据")
    public ResponseResult deleteEnterDoe(
            @RequestParam @ApiParam("实验设计判定Key") String doeSig,
            @RequestParam @ApiParam("判定依据Key") String criterionKey,
            @RequestHeader("X-UserId") String userId) {
        //获取实验设计配置
        DoEConfig doe = doeConfigService.getDoeById(doeSig);

        if (doe == null) {
            return ResponseResult.error("实验设计配置");
        }

        ScenarioLifecycleCtrl scenarioLifecycleCtrls = doe.getScenarioLifecycleCtrls();
        if (scenarioLifecycleCtrls == null) {
            return ResponseResult.error("判定依据为空");
        }

        Criterion criterions = scenarioLifecycleCtrls.getCriterions();
        if (criterions == null) {
            return ResponseResult.error("起始判定依据为空");
        }

        List<CriterionDetail> enteringCriterions = criterions.getEnteringCriterions();

        enteringCriterions.removeIf(enter -> enter.getCriterionKeyword().equals(criterionKey));

        doe = doeConfigService.saveDoeLifeCycle(doe, userId);

        return ResponseResult.success(doe);
    }


    /*************************************终止判据**********************************************/
    /**
     * 添加实验设计配置终止判据
     *
     * @param criterionDetailDto the criterion detail dto
     * @param userId             the user id
     * @return response result
     */
    @PostMapping("saveExitDoe")
    @ApiOperation("添加实验设计配置终止判据")
    public ResponseResult saveExitDoe(@RequestBody @ApiParam("配置终止判断依据") CriterionDetailDto criterionDetailDto,
                                      @RequestHeader("X-UserId") String userId) {

        System.out.println("输出---");
        //获取实验设计配置
        DoEConfig doe = doeConfigService.getDoeById(criterionDetailDto.getDoeConfigSig());

        //获取想定下所有的判定依据
        ScenarioLifecycleCtrl scenarioLifecycleCtrls = doe.getScenarioLifecycleCtrls();
        if (scenarioLifecycleCtrls == null) {
            scenarioLifecycleCtrls = new ScenarioLifecycleCtrl();
        }

        //获取判定依据
        Criterion criterions = scenarioLifecycleCtrls.getCriterions();
        if (criterions == null) {
            criterions = new Criterion();
        }

        //获取终止判断依据
        List<CriterionDetail> exitCriterions = criterions.getExitingCriterions();

        CriterionDetail criteriaDetail = new CriterionDetail();
        BeanUtils.copyProperties(criterionDetailDto, criteriaDetail);

        if (exitCriterions == null) {
            exitCriterions = new ArrayList<>();
        }
        exitCriterions.add(criteriaDetail);

        criterions.setExitingCriterions(exitCriterions);

        scenarioLifecycleCtrls.setCriterions(criterions);
        doe.setScenarioLifecycleCtrls(scenarioLifecycleCtrls);

        doe = doeConfigService.saveDoeLifeCycle(doe, userId);

        return ResponseResult.success(doe);
    }


    /**
     * 添加实验设计配置终止判据
     *
     * @param criterionDetailDto the criterion detail dto
     * @param userId             the user id
     * @return response result
     */
    @PostMapping("updateExitDoe")
    @ApiOperation("修改实验设计配置结束判据")
    public ResponseResult updateExitDoe(@RequestBody @ApiParam("想定开始判断依据") CriterionDetailDto criterionDetailDto,
                                        @RequestHeader("X-UserId") String userId) {
        //获取实验设计配置
        DoEConfig doe = doeConfigService.getDoeById(criterionDetailDto.getDoeConfigSig());
        if (doe == null) {
            return ResponseResult.error("实验设计配置为空");
        }

        ScenarioLifecycleCtrl scenarioLifecycleCtrls = doe.getScenarioLifecycleCtrls();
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

        doe = doeConfigService.saveDoeLifeCycle(doe, userId);

        return ResponseResult.success(doe);
    }

    /**
     * 查询实验设计配置终止判据
     *
     * @param doeSig the doe sig
     * @return exit doe
     */
    @GetMapping("getExitDoe")
    @ApiOperation("查询实验设计配置终止判据")
    public ResponseResult getExitDoe(@RequestParam @ApiParam("实验设计判定Key") String doeSig) {
        //获取实验设计配置
        DoEConfig doe = doeConfigService.getDoeById(doeSig);

        //获取想定下所有的判定依据
        ScenarioLifecycleCtrl scenarioLifecycleCtrls = doe.getScenarioLifecycleCtrls();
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
     * 删除实验设计配置终止判据
     *
     * @param doeSig       the doe sig
     * @param criterionKey the criterion key
     * @param userId       the user id
     * @return response result
     */
    @PostMapping("deleteExitDoe")
    @ApiOperation("删除实验设计配置终止判据")
    public ResponseResult deleteExitDoe(
            @RequestParam @ApiParam("实验设计判定Key") String doeSig,
            @RequestParam @ApiParam("判定依据Key") String criterionKey,
            @RequestHeader("X-UserId") String userId) {
        //获取实验设计配置
        DoEConfig doe = doeConfigService.getDoeById(doeSig);
        if (doe == null) {
            return ResponseResult.error("实验设计为空");
        }

        ScenarioLifecycleCtrl scenarioLifecycleCtrls = doe.getScenarioLifecycleCtrls();
        if (scenarioLifecycleCtrls == null) {
            return ResponseResult.error("判定依据为空");
        }

        Criterion criterions = scenarioLifecycleCtrls.getCriterions();
        if (criterions == null) {
            return ResponseResult.error("起始判定依据为空");
        }

        List<CriterionDetail> exitCriterions = criterions.getExitingCriterions();

        exitCriterions.removeIf(enter -> enter.getCriterionKeyword().equals(criterionKey));

        doe = doeConfigService.saveDoeLifeCycle(doe, userId);

        return ResponseResult.success(doe);
    }


    /*************************************启停想定**********************************************/


    /**
     * 启动单个想定
     * 先校验数据，数据校验通过之后再进行数据发送
     * 根据实验设计配置id查询数据实验设计配置信息
     * 并把数据传给Gaeactor
     * 此处分两种情况：
     * 1、使用DOE方式启动单个想定
     * ip端口从Ks中的容器信息获取
     * 2、使用docker方式启动单个想定
     * ip端口从docker柔情其中获取，需要提前定义好并且再yml文件中进行配置。
     *
     * @param startParam the simulation id
     * @param userId     the user id
     * @return response result
     */
    @ApiOperation("启动想定")
    @PostMapping("startSimulation")
    public ResponseResult startSimulation(
            @RequestBody @ApiParam("启动方式") StartParam startParam,
            @RequestHeader("X-UserId") String userId
    ) {
        return doeConfigService.startSimulation(startParam, userId);
    }


    /**
     * 获取想定的启动进度
     * @return
     */
    @ApiOperation("启动想定")
    @PostMapping("getStartSse")
    public SseEmitter getStartSse(
            @RequestParam(required = false) @ApiParam("记录Id") String recordSig
    ) {
        return doeConfigService.getStartSse(recordSig);
    }



    /**
     * 判断当前用户是否可以启动新的想定
     *
     * @param userId
     * @return
     */
    @ApiOperation("判断当前用户是否可以启动新的想定")
    @GetMapping("canStartNewSimulation")
    public ResponseResult canStartNewSimulation(@RequestHeader("X-UserId") String userId) {
        //判断当前用户是否可以启动DoE
        boolean enable = doeConfigService.canStartNewSimulation(userId);
        if (enable) {
            return ResponseResult.success(true);
        } else {
            return ResponseResult.none("当前用户启动数量已到最大,如需添加请联系管理员");
        }
    }


    /**
     * 运行时加入装备
     *
     * @param agentId
     * @return
     */
    @ApiOperation("运行时加入装备")
    @PostMapping("appendAgentInstRunning")
    public ResponseResult appendAgentInstRunning(@RequestParam @ApiParam("实例Id") String agentId, @RequestParam @ApiParam("想定Id") String simulationSig) {
        System.out.println(agentId);
        String message = doeConfigService.appendAgentInstRunning(agentId, simulationSig);
        return ResponseResult.success(message);
    }


    /**
     * 获取所有运行实例的ip端口信息
     * ?是不是得按照配置查对应的运行??
     *
     * @param simulationSig the simulation sig
     * @return response result
     */
    @GetMapping("doeRuntimeInstance")
    @ApiOperation("获取所有运行实例的ip端口信息")
    public ResponseResult doeRuntimeInstance(@RequestParam(required = false) @ApiParam("不使用DoE时需要传") String simulationSig) {
        List<DoeInstanceConnect> doeInstanceConnect = doeConfigService.getDoeRuntimeInstance(simulationSig);
        if (doeInstanceConnect == null) {
            return ResponseResult.none("未找到相关的 DoeResult");
        } else {
            return ResponseResult.success(doeInstanceConnect);
        }
    }


    /**
     * 停止想定并启动排队中的记录
     *
     * @param stopParam the config id
     * @return response result
     */
    @ApiOperation("停止并启动排队中的记录")
    @PostMapping("stopSimulation")
    public SseEmitter stopSimulation(
            @RequestBody @ApiParam("停止想定参数") StopParam stopParam
    ) {
        SseEmitter emitter = new SseEmitter(0L);
        doeConfigService.stopSimulation(stopParam,emitter);
        return emitter;
    }


    /**
     * 暂停想定
     *
     * @param ctrlParam

     * @return
     */
    @PostMapping("pauseSimulation")
    @ApiOperation("暂停想定")
    public ResponseResult pauseSimulation(
            @RequestBody @ApiParam("控制Doe参数") CtrlParam  ctrlParam) {
        ResponseResult result = doeConfigService.pauseSimulation(ctrlParam);
        return result;
    }

    /**
     * 重启想定
     *
     * @param ctrlParam
     * @return
     */
    @PostMapping("resumeSimulation")
    @ApiOperation("重启想定")
    public ResponseResult resumeSimulation(
            @RequestBody @ApiParam("控制Doe参数") CtrlParam  ctrlParam) {
        ResponseResult result = doeConfigService.resumeSimulation(ctrlParam);
        return result;
    }


    /**
     * 获取所有启动的配置的信息
     *
     * @return running doe container
     */
    @GetMapping("getRunningDoeContainer")
    @ApiOperation("获取所有启动的配置的信息")
    public ResponseResult getRunningDoeContainer() {
        List<String> doeConfig = doeConfigService.getRunDoE();
        return ResponseResult.success(doeConfig);
    }


    /**
     * * 获取所有启动的DoE启动后的连接信息
     *
     * @param simulationSig the simulation sig
     * @return container status
     */
    @GetMapping("getContainerStatus")
    @ApiOperation("获取DoE启动后的连接信息")
    public SseEmitter getContainerStatus(
            @RequestParam @ApiParam("想定id") String simulationSig,
            @RequestParam(required = false) @ApiParam("记录Id") String recordSig
    ) {
        SseEmitter emitter = new SseEmitter(0L);
        doeConfigService.getContainerStatus(emitter, simulationSig, recordSig);
        return emitter;
    }


    /**
     * * 获取所有启动的DoE启动后的连接信息
     *
     * @param simulationSig the simulation sig
     * @return container status
     */
    @GetMapping("getSimulationPort")
    @ApiOperation("获取DoE/想定启动后的连接信息")
    public ResponseResult getSimulationPort(
            @RequestParam @ApiParam("想定id") String simulationSig,
            @RequestParam(required = false) @ApiParam("记录Id") String recordSig
    ) {
        return  doeConfigService.getSimulationPort(simulationSig, recordSig);
    }


    /**
     * 获取指定DoE下指定运行启动需要的所有数据
     * 指定doeId和运行Id
     *
     * @param recordSig the doe inst id
     * @return doe inst data
     */
    @GetMapping("getDoeInstData")
    @ApiOperation("获取指定DoE下指定运行启动需要的所有数据")
    public ResponseEntity getDoeInstData(@RequestParam @ApiParam("运行的Id") String recordSig) {
        ResponseEntity entity = doeConfigService.doeInstData(recordSig);
        return entity;
    }



    /**
     * 获取docker启动时释放的端口
     *
     * @return doe ports
     */
    @GetMapping("getDoePorts")
    @ApiOperation("获取指定想定下所有DoE")
    public ResponseResult getDoePorts() {
        List<Integer> ports = gaeactorUtil.ports;
        return ResponseResult.success(ports);
    }
}
