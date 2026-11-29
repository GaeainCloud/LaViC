package com.gaea.controller.plugin;


import com.gaea.agent.dto.FldmdDto;
import com.gaea.agent.dto.OODADto;
import com.gaea.agent.dto.SmdDto;
import com.gaea.agent.dto.VariableDto;
import com.gaea.agent.pojo.*;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.plugin.pojo.SmdComponent;
import com.gaea.service.plugin.SmdComponentService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.BeanUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.util.ArrayList;
import java.util.List;


/**
 * @Description: 感知组件控制器
 * @Author: lrr
 * @Date: 2023 /8/16 10:10
 */
@RestController
@Controller("smdComponent")
@Api(description = "感知组件控制器", tags = "感知组件控制器")
public class SmdComponentController {
    @Autowired
    private SmdComponentService smdComponentService;


    /**
     * 添加感知组件
     *
     * @param smdComponent 需要新增的感知组件数据
     * @param userId       当前登录的用户
     * @return ResponseResult 新增成功/不成功以及原因
     */
    @ApiOperation("添加感知组件")
    @PostMapping("/saveSmdComponent")
    public ResponseResult saveSmdComponent(@RequestBody @ApiParam("感知组件对象") SmdComponent smdComponent,
                                           @RequestHeader("X-UserId") String userId) {
        smdComponent = smdComponentService.saveSmdComponent(smdComponent, userId);
        if (smdComponent != null) {
            return ResponseResult.success(smdComponent);
        } else {
            return ResponseResult.none("添加失败");
        }
    }


    /**
     * 修改感知组件
     *
     * @param smdComponent
     * @param userId
     * @return
     */
    @ApiOperation("修改感知组件")
    @PostMapping("/updateSmdComponent")
    public ResponseResult updateSmdComponent(@RequestBody @ApiParam("感知组件对象") SmdComponent smdComponent,
                                             @RequestHeader("X-UserId") String userId) {
        if (smdComponent.getAgentKey() == null || smdComponent.getAgentKey().equals("")) {
            return ResponseResult.none("AgentKey不能为空");
        }
        smdComponent = smdComponentService.updateSmdComponent(smdComponent, userId);
        if (smdComponent != null) {
            return ResponseResult.success(smdComponent);
        } else {
            return ResponseResult.none("修改失败");
        }
    }


    /**
     * 分页查询感知组件
     *
     * @param pageNum
     * @param pageSize
     * @return
     */
    @ApiOperation("分页查询感知组件")
    @GetMapping("/getAllSmdComponent")
    public ResponseResult getAllSmdComponent(@RequestParam(required = true, defaultValue = "1") @ApiParam("当前页") String pageNum,
                                             @RequestParam(required = true, defaultValue = "10") @ApiParam("每页条数") String pageSize,
                                             @RequestParam(required = false) @ApiParam("感知组件名称") String smdComponentName,
                                             @RequestParam(required = false) @ApiParam("创建人") String createdBy
                                             ) {
        Page<SmdComponent> smds = smdComponentService.getAllSmdComponent(pageNum, pageSize,smdComponentName,createdBy);

        return ResponseResult.success(smds);
    }


    /**
     * 根据Id查询感知组件
     *
     * @param agentKey
     * @return
     */
    @ApiOperation("根据Id查询感知组件")
    @GetMapping("/getSmdComponentByAgentKey")
    public ResponseResult getSmdComponentByAgentKey(@RequestParam @ApiParam("AgentKey") String agentKey) {
        SmdComponent smdComponent = smdComponentService.getSmdComponentByAgentKey(agentKey);
        return ResponseResult.success(smdComponent);
    }


    /**
     * 根据Id删除感知组件
     *
     * @param agentKey
     * @return
     */
    @ApiOperation("根据Id删除感知组件")
    @PostMapping("/deleteSmdComponentByAgentKey")
    public ResponseResult deleteSmdComponentByAgentKey(@RequestParam @ApiParam("AgentKey") String agentKey) {
        boolean flag = smdComponentService.deleteSmdComponentByAgentKey(agentKey);
        if (flag) {
            return ResponseResult.success("删除成功");
        }
        return ResponseResult.notFound("删除失败");
    }


    /**********************************FLDMD场域的增删改查******************************************/
    /**
     * 根据id为某一个Agent添加场域
     *
     * @param fldmd  the fldmd
     * @param userId the user id
     * @return response result
     */
    @PostMapping("saveFldmdForSC")
    @ApiOperation("根据id为某一个Agent添加场域")
    public ResponseResult saveFldmdForSC(@RequestBody @ApiParam("感知域对象") FldmdDto fldmd,
                                         @RequestHeader("X-UserId") String userId) {
        SmdComponent smdComponent = smdComponentService.getSmdComponentByAgentKey(fldmd.getAgentKey());

        List<Fldmd> fldmds = smdComponent.getFldmds();
        if (fldmds == null) {
            fldmds = new ArrayList<>();
        }
        Fldmd fldmd1 = new Fldmd();
        BeanUtils.copyProperties(fldmd, fldmd1);

        List<Smd> smds = fldmd.getSmds();
        if(smds!=null && !smds.isEmpty()){
            for (Smd smd : smds) {
                smd.setFldid(fldmd1.getFldmdkey());
            }
        }


        fldmd1.setSmds(smds);

        fldmds.add(fldmd1);
        
        smdComponent.setFldmds(fldmds);


        smdComponent = smdComponentService.updateSmdComponent(smdComponent, userId);
        if (smdComponent != null) {
            return ResponseResult.success(fldmd1);
        } else {
            return ResponseResult.none("添加失败");
        }
    }


    /***
     * 修改某一个Agent中的场域
     * @param fldmd the fldmd
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/updateFldmdforSC")
    @ApiOperation("修改某一个Agent中的场域")
    public ResponseResult updateFldmdforSC(@RequestBody @ApiParam("感知域对象") FldmdDto fldmd,
                                           @RequestHeader("X-UserId") String userId) {

        SmdComponent smdComponent = smdComponentService.getSmdComponentByAgentKey(fldmd.getAgentKey());


        if (smdComponent == null) {
            return ResponseResult.error("感知组件不存在");
        }

        List<Fldmd> fldmds = smdComponent.getFldmds();
        if (fldmds == null) {
            return ResponseResult.error("Agent中没有场域");
        }
        Fldmd fldmd1 = new Fldmd();
        BeanUtils.copyProperties(fldmd, fldmd1);

        for (Fldmd fld : fldmds) {
            if (fld.getFldmdkey().equalsIgnoreCase(fldmd.getFldmdkey())) {
                fldmds.remove(fld);
                fldmds.add(fldmd1);
                break;
            }
        }

        smdComponent = smdComponentService.updateSmdComponent(smdComponent, userId);

        return ResponseResult.success(smdComponent);
    }


    /**
     * 删除某一个Agent中的场域
     *
     * @param fldmdKey the fldmd key
     * @param agentKey the agent key
     * @param userId   the user id
     * @return response result
     */
    @PostMapping("/deleteFldmdforSC")
    @ApiOperation("删除某一个Agent中的场域")
    public ResponseResult deleteFldmdforSC(@RequestParam @ApiParam("场域id") String fldmdKey,
                                           @RequestParam @ApiParam("AgentId") String agentKey,
                                           @RequestHeader("X-UserId") String userId) {
        SmdComponent smdComponent = smdComponentService.getSmdComponentByAgentKey(agentKey);

        if (smdComponent == null) {
            return ResponseResult.error("感知组件不存在");
        }

        List<Fldmd> fldmds = smdComponent.getFldmds();
        if (fldmds == null) {
            return ResponseResult.error("场域不存在");
        }


        fldmds.removeIf(fld -> fld.getFldmdkey().equalsIgnoreCase(fldmdKey));
        smdComponent = smdComponentService.updateSmdComponent(smdComponent, userId);

        return ResponseResult.success(smdComponent);

    }


    /**
     * 根据AgentKey查询所有场域
     *
     * @param agentKey the agent key
     * @return response result
     */
    @PostMapping("selectFldmdForSC")
    @ApiOperation("根据id查询某一个Agent下的场域")
    public ResponseResult selectFldmdForSC(@RequestParam @ApiParam("AgentKey") String agentKey) {
        SmdComponent smdComponent = smdComponentService.getSmdComponentByAgentKey(agentKey);
        List<Fldmd> fldmds = smdComponent.getFldmds();
        if (fldmds == null) {
            fldmds = new ArrayList<>();
        }
        if (fldmds != null) {
            return ResponseResult.success(fldmds);
        } else {
            return ResponseResult.error("暂无数据");
        }
    }

    /**********************************场域下感知域的增删改查******************************************/


    /**
     * 增加某一个场域下的感知域
     *
     * @param smd    the smd
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/saveSCSmdforFldmd")
    @ApiOperation("增加某一个场域下的感知域")
    public ResponseResult saveSCSmd(@RequestBody @ApiParam("感知域对象") SmdDto smd,
                                    @RequestHeader("X-UserId") String userId) {

        SmdComponent smdComponent = smdComponentService.getSmdComponentByAgentKey(smd.getAgentKey());
        List<Fldmd> fldmds = smdComponent.getFldmds();
        if (fldmds == null) {
            fldmds = new ArrayList<>();
        }


        Smd smd1 = new Smd();
        for (Fldmd fldmd : fldmds) {
            if (fldmd.getFldmdkey().equalsIgnoreCase(smd.getFldmdKey())) {
                List<Smd> smds = fldmd.getSmds();
                if (smds == null || smds.size() == 0) {
                    smds = new ArrayList<>();
                }

                BeanUtils.copyProperties(smd, smd1);
                smd.setFldid(fldmd.getFldmdkey());
                smds.add(smd1);
                fldmd.setSmds(smds);
                break;
            }
        }
        smdComponent.setFldmds(fldmds);


        smdComponent = smdComponentService.updateSmdComponent(smdComponent, userId);


        if (smdComponent != null) {
            return ResponseResult.success(smd1);
        } else {
            return ResponseResult.none("保存失败");
        }
    }


    /**
     * 修改某一个场域下的感知域
     *
     * @param smd    the smd
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/updateSCSmd")
    @ApiOperation("修改某一个场域下的感知域")
    public ResponseResult updateSCSmd(@RequestBody @ApiParam("感知域对象") SmdDto smd,
                                      @RequestHeader("X-UserId") String userId) {
        SmdComponent smdComponent = smdComponentService.getSmdComponentByAgentKey(smd.getAgentKey());
        List<Fldmd> fldmds = smdComponent.getFldmds();
        if (fldmds == null) {
            return ResponseResult.success("感知组件对应的感知范围集合为空");
        }


        for (Fldmd fldmd : fldmds) {
            if (fldmd.getFldmdkey().equalsIgnoreCase(smd.getFldmdKey())) {
                List<Smd> smds = fldmd.getSmds();
                if (smds == null) {
                    System.out.println("查询到的感知域为空");
                    break;
                }
                for (Smd smd1 : smds) {
                    if (smd.getModsig().equals(smd1.getModsig())) {
                        BeanUtils.copyProperties(smd, smd1);
                    }
                }
                fldmd.setSmds(smds);
                break;
            }
        }
        smdComponent.setFldmds(fldmds);

        smdComponent = smdComponentService.updateSmdComponent(smdComponent, userId);

        if (smdComponent != null) {
            return ResponseResult.success(smdComponent);
        } else {
            return ResponseResult.none("修改失败");
        }
    }


    /**
     * 删除某一个场域下的感知域
     *
     * @param scKey
     * @param smdSig
     * @return
     */
    @PostMapping("/deleteSCSmd")
    @ApiOperation("删除某一个场域下的感知域")
    public ResponseResult deleteSCSmd(@RequestBody @ApiParam("感知组件Id") String scKey,
                                      @RequestBody @ApiParam("感知范围id") String fldid,
                                      @RequestBody @ApiParam("感知域Id") String smdSig,
                                      @RequestHeader("X-UserId") String userId) {

        SmdComponent smdComponent = smdComponentService.getSmdComponentByAgentKey(scKey);
        List<Fldmd> fldmds = smdComponent.getFldmds();
        if (fldmds == null) {
            fldmds = new ArrayList<>();
        }


        for (Fldmd fldmd : fldmds) {
            if (fldmd.getFldmdkey().equalsIgnoreCase(fldid)) {
                List<Smd> smds = fldmd.getSmds();
                if (smds == null || smds.isEmpty()) {
                    continue;
                }
                // 使用removeIf方法删除匹配的Smd对象
                smds.removeIf(smd1 -> smdSig.equals(smd1.getModsig()));
                fldmd.setSmds(smds);
                break;
            }
        }

        smdComponent.setFldmds(fldmds);

        smdComponent = smdComponentService.updateSmdComponent(smdComponent, userId);

        if (smdComponent != null) {
            return ResponseResult.success(smdComponent);
        } else {
            return ResponseResult.none("修改失败");
        }
    }

    /**********************************变量增删改查******************************************/

    /**
     * 添加变量
     *
     * @param variable the variable
     * @param userId   the user id
     * @return response result
     */
    @ApiOperation("添加变量")
    @PostMapping("/saveSCVariable")
    public ResponseResult saveSCVariable(@RequestBody @ApiParam("变量对象") VariableDto variable,
                                         @RequestHeader("X-UserId") String userId) {
        SmdComponent smdComponent = smdComponentService.getSmdComponentByAgentKey(variable.getAgentKey());

        if (smdComponent == null) {
            return ResponseResult.error("agent不存在");
        }


        //添加varpoll
        List<VarPool> varpool = smdComponent.getVarpool();
        VarPool pool = new VarPool(variable.getVarSig(), variable.getVarDefault());
        varpool.add(pool);
        smdComponent.setVarpool(varpool);

        //添加参数
        List<Variable> vardefs = smdComponent.getVardefs();
        Variable variable1 = new Variable();
        BeanUtils.copyProperties(variable, variable1);
        variable1.setVarIndexCode(vardefs.size());
        vardefs.add(variable1);
        smdComponent.setVardefs(vardefs);


        smdComponent = smdComponentService.updateSmdComponent(smdComponent, userId);


        return ResponseResult.success(variable1);

    }


    /**
     * 修稿变量
     *
     * @param variable the variable
     * @param userId   the user id
     * @return response result
     */
    @ApiOperation("修改变量")
    @PostMapping("/updateSCVariable")
    public ResponseResult updateSCVariable(@RequestBody @ApiParam("变量对象") VariableDto variable,
                                           @RequestHeader("X-UserId") String userId) {

        SmdComponent smdComponent = smdComponentService.getSmdComponentByAgentKey(variable.getAgentKey());

        List<Variable> vardefs = smdComponent.getVardefs();
        List<VarPool> varpool = smdComponent.getVarpool();


        //修改varpool
        for (VarPool vpool : varpool) {
            if (variable.getVarSig().equalsIgnoreCase(vpool.getVarSig())) {
                VarPool pool = new VarPool(variable.getVarSig(), variable.getVarDefault());
                varpool.remove(vpool);
                varpool.add(pool);
                break;
            }
        }
        smdComponent.setVarpool(varpool);


        //修改参数
        for (Variable var : vardefs) {
            if (variable.getVarSig().equalsIgnoreCase(var.getVarSig())) {
                System.out.println("修改");
                Variable variable1 = new Variable();
                BeanUtils.copyProperties(variable, variable1);
                vardefs.remove(var);
                vardefs.add(variable1);
                break;
            }
        }
        smdComponent.setVardefs(vardefs);


        smdComponent = smdComponentService.updateSmdComponent(smdComponent, userId);

        return ResponseResult.success(smdComponent);
    }


    /**
     * * 删除变量
     *
     * @param agentKey   the agent key
     * @param varKeyword the var keyword
     * @param varSig     the var sig
     * @param userId     the user id
     * @return response result
     */
    @ApiOperation("删除变量")
    @PostMapping("/deleteSCVariable")
    public ResponseResult deleteSCVariable(@RequestParam @ApiParam("agentKey") String agentKey,
                                           @RequestParam @ApiParam("变量keyword") String varKeyword,
                                           @RequestParam @ApiParam("参数标签") String varSig,
                                           @RequestHeader("X-UserId") String userId) {
        if (agentKey == null || varKeyword == null) {
            return ResponseResult.error("参数错误");
        }

        SmdComponent smdComponent = smdComponentService.getSmdComponentByAgentKey(agentKey);
        List<Variable> vardefs = smdComponent.getVardefs();
        List<VarPool> varpool = smdComponent.getVarpool();


        //删除varpool
        for (VarPool vpool : varpool) {
            if (varSig.equalsIgnoreCase(vpool.getVarSig())) {
                varpool.remove(vpool);
                break;
            }
        }
        smdComponent.setVarpool(varpool);


        //删除参数
        for (Variable var : vardefs) {
            if (varKeyword.equalsIgnoreCase(var.getVarKeyword())) {
                vardefs.remove(var);
                smdComponent.setVardefs(vardefs);
                break;
            }
        }

        smdComponent = smdComponentService.updateSmdComponent(smdComponent, userId);

        return ResponseResult.success(smdComponent);
    }

    /**
     * 查询所有变量
     *
     * @param agentKey the agent key
     * @return all variable
     */
    @ApiOperation("查询所有变量")
    @GetMapping("/getAllSCVariable")
    public ResponseResult getAllSCVariable(@RequestParam @ApiParam("agentKey") String agentKey) {
        SmdComponent smdComponent = smdComponentService.getSmdComponentByAgentKey(agentKey);
        if (smdComponent == null) {
            return ResponseResult.error("agent不存在");
        }

        //添加参数
        List<Variable> vardefs = smdComponent.getVardefs();

        return ResponseResult.success(vardefs);
    }

    /**
     * 根据Id查询所有变量
     *
     * @param agentKey the agent key
     * @param varSig   the var sig
     * @return variable by id
     */
    @ApiOperation("根据Id查询所有变量")
    @GetMapping("/getSCVariableById")
    public ResponseResult getSCVariableById(@RequestParam @ApiParam("agentKey") String agentKey,
                                            @RequestParam @ApiParam("变量keyword") String varSig
    ) {
        SmdComponent smdComponent = smdComponentService.getSmdComponentByAgentKey(agentKey);
        if (smdComponent == null) {
            return ResponseResult.error("agent不存在");
        }

        //添加参数
        List<Variable> vardefs = smdComponent.getVardefs();

        for (Variable var : vardefs) {
            if (var.getVarSig().equals(varSig)) {
                return ResponseResult.success(var);
            }

        }

        return ResponseResult.success(vardefs);
    }


    /*******************************感知组件中的ooda************************************/
    /**********************************OODA增删改查******************************************/


    /**
     * 添加OODA数据到感知组件中
     *
     * @param ooda   the ooda
     * @param userId the user id
     * @return response result
     */
    @ApiOperation("保存OODA数据")
    @PostMapping("/saveSCOODA")
    public ResponseResult saveSCOODA(@RequestBody @ApiParam("OODA对象") OODADto ooda,
                                     @RequestHeader("X-UserId") String userId) {
        if (ooda == null) {
            return ResponseResult.error("参数错误");
        }

        SmdComponent smdComponent = smdComponentService.getSmdComponentByAgentKey(ooda.getAgentKey());

        List<OODA> oodas = smdComponent.getOodas();

        if (oodas == null || oodas.size() == 0) {
            oodas = new ArrayList<>();
        }

        OODA ooda2 = new OODA();
        BeanUtils.copyProperties(ooda, ooda2);
        oodas.add(ooda2);

        smdComponent.setOodas(oodas);


        smdComponent = smdComponentService.updateSmdComponent(smdComponent, userId);


        return ResponseResult.success(ooda2);

    }


    /**
     * 修改OODA
     *
     * @param ooda   the ooda
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/updateSCOODAData")
    @ApiOperation("修改OODA")
    public ResponseResult updateSCOODADate(@RequestBody @ApiParam("OODA对象") OODADto ooda,
                                           @RequestHeader("X-UserId") String userId) {

        if (ooda == null) {
            return ResponseResult.error("参数错误");
        }

        SmdComponent smdComponent = smdComponentService.getSmdComponentByAgentKey(ooda.getAgentKey());

        List<OODA> oodas = smdComponent.getOodas();

        if (oodas == null || oodas.size() == 0) {
            return ResponseResult.error("OODA数据为空");
        }

        for (OODA ooda1 : oodas) {
            if (ooda1.getScriptId().equalsIgnoreCase(ooda.getScriptId())) {
                oodas.remove(ooda1);
                OODA ooda2 = new OODA();
                BeanUtils.copyProperties(ooda, ooda2);
                oodas.add(ooda2);
                break;
            }

        }


        smdComponent = smdComponentService.updateSmdComponent(smdComponent, userId);


        return ResponseResult.success(smdComponent);
    }


    /**
     * 删除OODA
     *
     * @param agentKey the agent key
     * @param scriptId the script id
     * @param userId   the user id
     * @return response result
     */
    @PostMapping("/deleteSCOODAData")
    @ApiOperation("删除OODA")
    public ResponseResult deleteSCOODADate(@RequestParam @ApiParam("agentKey") String agentKey,
                                           @RequestParam @ApiParam("scriptId") String scriptId,
                                           @RequestHeader("X-UserId") String userId) {

        if (agentKey == null || scriptId == null) {
            return ResponseResult.error("参数错误");
        }

        SmdComponent smdComponent = smdComponentService.getSmdComponentByAgentKey(agentKey);

        List<OODA> oodas = smdComponent.getOodas();

        for (OODA ooda : oodas) {
            if (scriptId.equals(ooda.getScriptId())) {
                oodas.remove(ooda);
                break;
            }
        }


        smdComponent = smdComponentService.updateSmdComponent(smdComponent, userId);


        return ResponseResult.success(smdComponent);
    }

    /**
     * 查询所有OODA
     *
     * @param agentKey the agent key
     * @return all ooda data
     */
    @GetMapping("/getAllSCOODAData")
    @ApiOperation("查询所有OODA")
    public ResponseResult getAllSCOODAData(@RequestParam @ApiParam("agentKey") String agentKey) {
        SmdComponent smdComponent = smdComponentService.getSmdComponentByAgentKey(agentKey);
        if (smdComponent == null) {
            return ResponseResult.error("Agent不存在");
        }

        List<OODA> oodas = smdComponent.getOodas();

        List<OODADto> oodasDtos = new ArrayList<>();
        for (OODA ooda : oodas) {
            OODADto oodaDto = new OODADto();
            BeanUtils.copyProperties(ooda, oodaDto);
            oodasDtos.add(oodaDto);
        }

        return ResponseResult.success(oodas);
    }


    /**
     * 根据Id查询OODA
     *
     * @param agentKey the agent key
     * @param oodaId   the ooda id
     * @return ooda by id
     */
    @GetMapping("/getSCOODAById")
    @ApiOperation("根据Id查询OODA")
    public ResponseResult getSCOODAById(
            @RequestParam @ApiParam("agentKey") String agentKey,
            @RequestParam @ApiParam("oodaId") String oodaId) {
        SmdComponent smdComponent = smdComponentService.getSmdComponentByAgentKey(agentKey);
        if (smdComponent == null) {
            return ResponseResult.error("Agent不存在");
        }

        List<OODA> oodas = smdComponent.getOodas();

        for (OODA ooda : oodas) {
            if (ooda.getScriptId().equalsIgnoreCase(oodaId)) {
                return ResponseResult.success(ooda);
            }
        }

        return ResponseResult.success(oodas);
    }

}
