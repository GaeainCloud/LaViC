package com.gaea.controller.agent;


import com.gaea.agent.pojo.EntityAndWaypoint;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.agent.WaypointService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.util.List;

/**
 * The type Waypoint controller.
 *
 * @Author lrr
 * @Date 2023 /8/16 10:11
 */
@RestController
@Controller("waypoint")
@Api(description = "Agent与航点", tags = "Agent与航点")
public class WaypointController {
    @Autowired
    private WaypointService waypointService;

    /**
     * 添加航点
     *
     * @param entityAndWaypoint the entity and waypoint
     * @return response result
     */
    @ApiOperation("添加航点")
    @PostMapping("/saveWaypoint")
    public ResponseResult saveWaypoint(@RequestBody @ApiParam("航点对象") EntityAndWaypoint entityAndWaypoint){
        entityAndWaypoint = waypointService.saveWaypoint(entityAndWaypoint);
        if(entityAndWaypoint !=null){
            return ResponseResult.success("添加成功");
        }else{
            return ResponseResult.error("添加失败");
        }
    }


    /**
     * 查询所有航点
     *
     * @return all waypoint
     */
    @GetMapping("getAllWaypoint")
    @ApiOperation("查询所有航点")
    public ResponseResult getAllWaypoint() {
        List<EntityAndWaypoint> allEntityAndWaypoint = waypointService.getAllWaypoint();
        if (allEntityAndWaypoint != null && allEntityAndWaypoint.size() > 0) {
            return ResponseResult.success(allEntityAndWaypoint);
        } else {
            return ResponseResult.error("暂无Agent数据");
        }
    }


    /**
     * 修改航点
     *
     * @param entityAndWaypoint the entity and waypoint
     * @return response result
     */
    @PostMapping("updateWaypoint")
    @ApiOperation("修改航点")
    public  ResponseResult updateWaypoint(@RequestBody @ApiParam("航点对象") EntityAndWaypoint entityAndWaypoint){
        entityAndWaypoint = waypointService.saveWaypoint(entityAndWaypoint);
        if(entityAndWaypoint !=null){
            return ResponseResult.success("添加成功");
        }else{
            return ResponseResult.error("添加失败");
        }
    }


    /**
     * 根据id查询航点
     *
     * @param id the id
     * @return waypoint by id
     */
    @GetMapping("getWaypointById")
    @ApiOperation("根据id查询航点")
    public ResponseResult getWaypointById(@RequestParam @ApiParam("航点id") String id){
        EntityAndWaypoint entityAndWaypoint = waypointService.getWaypoint(id);
        if(entityAndWaypoint !=null){
            return ResponseResult.success(entityAndWaypoint);
        }else{
            return ResponseResult.error("暂无数据");
        }
    }


    /**
     * Delete waypoint response result.
     *
     * @param id the id
     * @return the response result
     */
    @PostMapping("deleteWaypoint")
    @ApiOperation("删除Agent下的航点")
    public ResponseResult deleteWaypoint(@RequestParam @ApiParam("航点id") String id){
        if(waypointService.deleteWaypoint(id)){
            return ResponseResult.success("删除成功");
        }else{
            return ResponseResult.error("删除失败");
        }
    }
}
