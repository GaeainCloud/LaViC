package com.gaea.controller.agent;


import com.gaea.agentinst.dto.FormationDto;
import com.gaea.agentinst.dto.FormationMemberDto;
import com.gaea.agentinst.pojo.Formation;
import com.gaea.agentinst.pojo.FormationMember;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.doe.gaeactor.Formations;
import com.gaea.service.agent.FormationService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.util.List;

/**
 * The type Formation controller.
 */
@RestController
@Controller("formation")
@Api(description = "编队编成管理：负责Agent实例的编队组织、编成管理等操作", tags = "编队编成管理")
public class FormationController {
    @Autowired
    private FormationService formationService;


    /**
     * 添加编队编成
     *
     * @param formation the formation
     * @return response result
     */
    @PostMapping("saveFormation")
    @ApiOperation(value = "创建编队", notes = "创建新的编队组织")
    public ResponseResult saveFormation(@RequestBody @ApiParam(value = "编队信息") Formation formation) {
        formation = formationService.saveFormation(formation);
        return ResponseResult.success(formation);
    }

    /**
     * 修改编队编成信息
     *
     * @param formation the formation
     * @return response result
     */
    @PostMapping("updateFormation")
    @ApiOperation(value = "更新编队", notes = "修改现有编队的信息")
    public ResponseResult updateFormation(@RequestBody @ApiParam(value = "编队信息") Formation formation) {
        formation = formationService.saveFormation(formation);
        return ResponseResult.success(formation);
    }


    /**
     * 删除编队编成
     *
     * @param formationSig the formation sig
     * @return response result
     */
    @PostMapping("deleteFormation")
    @ApiOperation(value = "删除编队", notes = "删除指定的编队及其关联信息")
    public ResponseResult deleteFormationById(@RequestParam @ApiParam(value = "编队ID") String formationSig) {
        boolean flag = formationService.deleteFormation(formationSig);
        return ResponseResult.success(flag);
    }

    /**
     * 查询所有编队编成
     *
     * @param
     * @return all formation
     */
    @GetMapping("getAllFormation")
    @ApiOperation(value = "查询编队列表", notes = "分页查询所有编队信息")
    public ResponseResult getAllFormation(
            @RequestParam(required = false) @ApiParam(value = "编队模式") Integer formationPattern,
            @RequestParam(required = false) @ApiParam(value = "编队") String formationName,
            @RequestParam(required = true, defaultValue = "1") @ApiParam(value = "当前页码") String pageNum,
            @RequestParam(required = true, defaultValue = "10") @ApiParam(value = "每页条数") String pageSize
    ) {
        Page<Formation> formations = formationService.getAllFormation(formationPattern,formationName,pageNum,pageSize);
        return ResponseResult.success(formations);
    }


    /**
     * 根据编队编成Id查询编队编成信息
     *
     * @param formationSig the formation sig
     * @return formation by id
     */
    @GetMapping("getFormationById")
    @ApiOperation(value = "查询编队详情", notes = "根据编队ID查询详细信息")
    public ResponseResult getFormationById(@ApiParam(value = "编队ID") @RequestParam String formationSig) {
        Formation formation = formationService.getFormationById(formationSig);
        return ResponseResult.success(formation);
    }


//    /**
//     * 根据编队编成Id查询编队编成中的实例
//     * @param formationSig
//     * @return
//     */
//    @GetMapping("getRepeatedAgentInst")
//    @ApiOperation("查询编队编成中与想定重复的的实例")
//    public ResponseResult getRepeatedAgentInst(
//            @ApiParam("编队编成Id信息") @RequestParam String formationSig,
//            @ApiParam("想定ID") @RequestParam String simulationSig
//    ){
//        List<FormationMember> formationMembers = formationService.getRepeatedAgentInst(formationSig,simulationSig);
//        return ResponseResult.success(formationMembers);
//    }


    /**
     * 向某一个编队编成数据中导入实例
     *
     * @param member the member
     * @return response result
     */
    @PostMapping("saveMember")
    @ApiOperation("向某一个编队编成数据中导入实例")
    public ResponseResult saveMember(@RequestBody @ApiParam("编队编成成员数据") FormationMemberDto member) {
        Formation formation = formationService.saveMember(member);
        return ResponseResult.success(formation);
    }

    /**
     * 从某一个编队编成数据中删除实例
     *
     * @param formationSig the formation sig
     * @param memberId     the member id
     * @return response result
     */
    @PostMapping("deleteMember")
    @ApiOperation("从某一个编队编成数据中删除实例")
    public ResponseResult deleteMember(@ApiParam("编队编成Id信息") @RequestParam String formationSig,
                                       @ApiParam("成员Id信息,实例Id") @RequestParam String memberId) {
        Formation formation = formationService.deleteMember(formationSig, memberId);
        return ResponseResult.success(formation);
    }


    /**
     * 根据实例ID获取编队编成数据
     *
     * @param agentId       the agent id
     * @param simulationSig the simulation sig
     * @return formation by agent id
     */
    @GetMapping("getFormationByAgentId")
    @ApiOperation("根据实例ID获取编队编成数据")
    public ResponseResult getFormationByAgentId(
            @RequestParam @ApiParam("实例ID") String agentId,
            @RequestParam @ApiParam("想定Id") String simulationSig
    ) {
        List<FormationDto> formations = formationService.getFormationByAgentId(agentId, simulationSig);
        return ResponseResult.success(formations);
    }


    /**
     * 向想定下某个编队中添加实例
     *
     * @param formationId the formation id
     * @return main root in formation
     */
    @GetMapping("getMainRootInFormation")
    @ApiOperation("查询编队中是否有长机")
    public ResponseResult getMainRootInFormation(@RequestParam("formationId") @ApiParam("编队ID") String formationId) {
        Formation formation = formationService.getFormationById(formationId);
        if (formation.getFormationSig().equals(formationId)) {
            List<FormationMember> formationMembers = formation.getFormationMembers();
            for (FormationMember formationMember : formationMembers) {
                if (formationMember.isMainRoot()) {
                    return ResponseResult.success(true);
                }
            }
        }

        return ResponseResult.success(false);
    }
}
