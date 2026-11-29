package com.gaea.controller.agent;

import com.gaea.agent.pojo.AgentRelation;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.agent.AgentRelationService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.util.List;
import java.util.stream.Collectors;

/**
 * @Description: Agent关系控制器
 * @Author: lrr
 * @Date: 2023 /8/16 10:11
 */
@RestController
@Controller("agentRelation")
@Api(description = "装备关系管理：负责装备之间的关联关系配置和管理", tags = "装备关系管理")
public class AgentRelationController {
    @Autowired
    private AgentRelationService relationService;

    /**
     * 添加AgentRelation
     *
     * @param relation the relation
     * @return response result
     */
    @PostMapping("/saveAgentRelation")
    @ApiOperation(value = "创建装备关系", notes = "创建两个装备之间的关联关系")
    public ResponseResult saveAgentRelation(
            @RequestBody @ApiParam(value = "装备关系对象") AgentRelation relation,
            @RequestHeader("X-UserId") String userId) {
        relation = relationService.saveRelation(relation);
        if (relation != null) {
            return ResponseResult.success("添加成功");
        } else {
            return ResponseResult.error("添加失败");
        }
    }

    /**
     * 查询所有Agent
     *
     * @return all agent relation
     */
    @GetMapping("/getAllAgentRelation")
    @ApiOperation(value = "查询装备关系列表", notes = "分页查询所有装备关系")
    public ResponseResult getAllAgentRelation(
            @RequestParam(required = true, defaultValue = "1") @ApiParam(value = "当前页码") String pageNum,
            @RequestParam(required = true, defaultValue = "10") @ApiParam(value = "每页条数") String pageSize) {
        List<AgentRelation> allAgentRelation = relationService.getAllRelation();
        if (allAgentRelation != null && allAgentRelation.size() > 0) {
            return ResponseResult.success(allAgentRelation);
        } else {
            return ResponseResult.error("暂无Agent关系数据");
        }
    }

    /**
     * 修改Agent
     *
     * @param relation the relation
     * @return response result
     */
    @PostMapping("/updateAgentRelation")
    @ApiOperation(value = "更新装备关系", notes = "修改现有的装备关联关系")
    public ResponseResult updateAgentRelation(
            @RequestBody @ApiParam(value = "装备关系对象") AgentRelation relation,
            @RequestHeader("X-UserId") String userId) {
        relation = relationService.saveRelation(relation);
        if (relation != null) {
            return ResponseResult.success("添加成功");
        } else {
            return ResponseResult.error("添加失败");
        }
    }

    /**
     * 根据id查询Agent
     *
     * @param id the id
     * @return agent relation by id
     */
    @GetMapping("/getAgentRelationById")
    @ApiOperation(value = "查询装备关系详情", notes = "根据ID查询装备关系的详细信息")
    public ResponseResult getAgentRelationById(
            @RequestParam @ApiParam(value = "装备关系ID") String id) {
        AgentRelation relation = relationService.getRelation(id);
        if (relation != null) {
            return ResponseResult.success(relation);
        } else {
            return ResponseResult.error("暂无数据");
        }
    }

    /**
     * Delete agent relation response result.
     *
     * @param id the id
     * @return the response result
     */
    @PostMapping("/deleteAgentRelation")
    @ApiOperation(value = "删除装备关系", notes = "删除指定的装备关联关系")
    public ResponseResult deleteAgentRelation(
            @RequestParam @ApiParam(value = "装备关系ID") String id) {
        if (relationService.deleteRelation(id)) {
            return ResponseResult.success("删除成功");
        } else {
            return ResponseResult.error("删除失败");
        }
    }

    @GetMapping("/getAgentRelationByAgent")
    @ApiOperation(value = "查询装备相关关系", notes = "查询指定装备的所有关联关系")
    public ResponseResult getAgentRelationByAgent(
            @RequestParam @ApiParam(value = "装备ID") String agentId) {
        List<AgentRelation> allAgentRelation = relationService.getAllRelation();
        if (allAgentRelation == null || allAgentRelation.isEmpty()) {
            return ResponseResult.notFound("暂无Agent关系数据");
        }

        List<AgentRelation> relations = allAgentRelation.stream()
                .filter(relation -> agentId.equals(relation.getAgentParent()) || agentId.equals(relation.getAgentChild()))
                .collect(Collectors.toList());

        if (relations.isEmpty()) {
            return ResponseResult.notFound("未找到与该装备相关的关系");
        }

        return ResponseResult.success(relations);
    }
}
