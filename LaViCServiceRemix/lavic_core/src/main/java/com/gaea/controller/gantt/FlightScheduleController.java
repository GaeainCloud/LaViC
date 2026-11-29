package com.gaea.controller.gantt;


import com.gaea.cmo.util.ResponseResult;
import com.gaea.gantt.Flight;
import com.gaea.gantt.FlightSchedule;
import com.gaea.service.gantt.FlightScheduleService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.util.List;
import java.util.Optional;

@RestController
@Controller("flightSchedule")
@Api(description = "航班计划表数据", tags = "航班计划表数据")
public class FlightScheduleController {

    @Autowired
    private FlightScheduleService flightScheduleService;

    /**
     * 增删改查航班计划表
     */

    /**
     * 保存航班计划表数据
     * @return
     */
    @PostMapping("saveFlightSchedule")
    @ApiOperation("保存航班计划表数据")
    public ResponseResult saveFlightSchedule(@RequestBody @ApiParam("航班计划表信息") FlightSchedule flightSchedule){

        flightSchedule = flightScheduleService.saveFlightSchedule(flightSchedule);

        if (flightSchedule != null){
            return ResponseResult.success("保存航班计划表成功！");
        }else{
            return ResponseResult.error("保存航班计划表失败！");
        }

    }

    /**
     * 删除航班计划表数据
     * @param flightScheduleId
     * @return
     */
    @DeleteMapping("deleteFlightScheduleById")
    @ApiOperation("删除航班计划表数据")
    public ResponseResult deleteFlightScheduleById(@RequestParam @ApiParam("删除数据的id") String flightScheduleId){
        int deleteCount = flightScheduleService.deleteFlightScheduleById(flightScheduleId);
        if(deleteCount > 0){
            return ResponseResult.success("删除航班计划表成功！");
        }else{
            return ResponseResult.error("删除航班计划表失败！");
        }

    }

    /**
     * 分页查询，根据航班计划表名查询航班
     * @param pageNum
     * @param pageSize
     * @param flightScheduleName
     * @return
     */
    @GetMapping("getFlightScheduleList")
    @ApiOperation("获取航班计划表数据")
    public ResponseResult getFlightScheduleList(
            @RequestParam(defaultValue = "1") @ApiParam("pageNum") String pageNum,
            @RequestParam(defaultValue = "10") @ApiParam("pageSize") String pageSize,
            @RequestParam @ApiParam("航班计划表名") Optional<String> flightScheduleName
    ) {
        Page<FlightSchedule> page = flightScheduleService.getFlightScheduleList(pageNum, pageSize, flightScheduleName.orElse(null));
        return ResponseResult.success(page);
    }


    /**
     * 根据id获取航班计划表数据
     * @return
     */
    @GetMapping("getFlightScheduleById")
    @ApiOperation("根据id获取航班计划表数据")
    public ResponseResult getFlightScheduleById(@RequestParam @ApiParam("航班计划表信息") String id){
        FlightSchedule flightSchedule = flightScheduleService.getFlightScheduleById(id);
        if(flightSchedule != null){
            return ResponseResult.success(flightSchedule);
        }else{
            return ResponseResult.error("未查询到航班计划表");
        }
    }


    /**
     * 修改航班计划表数据
     * @return
     */
    @PostMapping("updateFlightSchedule")
    @ApiOperation("修改航班计划表数据")
    public ResponseResult updateFlightSchedule(@RequestBody @ApiParam("航班计划表信息") FlightSchedule flightSchedule){
        FlightSchedule flightSchedule1 = flightScheduleService.updateFlightSchedule(flightSchedule);
        if(flightSchedule1 != null){
            return ResponseResult.success("修改航班计划表数据成功！");
        }else {
            return ResponseResult.error("修改航班计划表数据失败！");
        }
    }


    /**
     * 根据parentId来查询在航班计划表下的航班时刻数据
     * @param parentId
     * @return
     */
    @GetMapping("getFlightByParentId")
    @ApiOperation("根据parentId获取flight")
    public ResponseResult getFlightByParentId(@RequestParam @ApiParam("parent的id") String parentId){
        List<Flight> flights = flightScheduleService.getFlightByParentId(parentId);
        return ResponseResult.success(flights);
    }


    @GetMapping("getFlightByParentIdAndFlightId")
    @ApiOperation("根据parentId和flightId获取一条flight数据")
    public ResponseResult getFlightByParentIdAndFlightId(@RequestParam @ApiParam("parent的id") String parentId,
                                                         @RequestParam @ApiParam("Flight的id") String flightId){
        Flight flight = flightScheduleService.getFlightByParentIdAndFlightId(parentId,flightId);
        if(flight != null){
            return ResponseResult.success(flight);
        }else{
            return ResponseResult.error("没有查到航班时刻信息！");
        }
    }

    @PostMapping("updateFlightScheduleName")
    @ApiOperation("修改航班计划名根据id")
    public ResponseResult updateFlightScheduleNameById(@RequestParam @ApiParam("航班计划表id") String flightScheduleId,
                                                       @RequestParam @ApiParam("航班计划名") String flightScheduleName,
                                                       @RequestHeader("X-UserId") String userId){
        // TODO 是否可以传进来登录用户
        FlightSchedule flightSchedule = flightScheduleService.updateFlightScheduleNameById(flightScheduleId,flightScheduleName);
        if(flightSchedule != null){
            return ResponseResult.success("修改航班计划名成功");
        }else{
            return ResponseResult.error("修改航班计划名失败");
        }
    }


    /**
     * 修改航班时刻表中的数据
     * @param flight
     * @return
     */
    @PostMapping("updateFlightByFlightId")
    @ApiOperation("修改航班时刻表数据")
    public ResponseResult updateFlightByFlightId(@RequestBody Flight flight){
        Flight flightAfter = flightScheduleService.updateFlightByFlightId(flight);
        if(flightAfter != null){
            return ResponseResult.success("修改航班时刻表成功");
        }else{
            return ResponseResult.error("没有查到航班时刻数据");
        }
    }

    @PostMapping("insertFlight")
    @ApiOperation("新增航班时刻表数据")
    public ResponseResult insertFlight(@RequestBody Flight flight){
        Flight gobackFlight = flightScheduleService.insertFlight(flight);
        if(gobackFlight != null){
            return ResponseResult.success(gobackFlight);
        }else{
            return ResponseResult.error("添加航班时刻表数据失败！");
        }
    }







}
