package com.gaea.controller.gantt;


import com.gaea.cmo.util.ResponseResult;
import com.gaea.gantt.Flight;
import com.gaea.gantt.GanttInfo;
import com.gaea.service.gantt.FlightService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.util.List;

@RestController
@Controller("flight")
@Api(description = "航班时刻表数据", tags = "航班时刻表数据")
public class FlightController {
    @Autowired
    private FlightService flightService;


    /**
     * 分页插叙航班时刻表信息
     * @return
     */
    @GetMapping("getFlightList")
    @ApiOperation("获取航班时刻表数据")
    public ResponseResult getFlightList(
            @RequestParam @ApiParam("pageNum") String pageNum,
            @RequestParam @ApiParam("pageSize") String pageSize,
            @RequestParam @ApiParam("想定ID") String simulationKey
    ) {
        Page<Flight> page = flightService.getFlightList(pageNum, pageSize, simulationKey);
        return ResponseResult.success(page);
    }



    /**
     * 分页查询航班时刻表信息
     * @return
     */
    @GetMapping("getAllFlight")
    @ApiOperation("获取所有的航班时刻表数据")
    public ResponseResult getAllFlight(
            @RequestParam @ApiParam("想定ID") String simulationKey
    ) {
        List<Flight> allFlight = flightService.getAllFlight(simulationKey);
        return ResponseResult.success(allFlight);
    }


    /**
     * 添加航班时刻表信息
     * @param ganttInfo
     * @return
     */
    @PostMapping("saveFlight")
    @ApiOperation("保存航班时刻表数据")
    public  ResponseResult saveFlight(
            @RequestBody  @ApiParam("航班时刻对象信息") GanttInfo ganttInfo
    ){
        //删除旧的数据
        ganttInfo = flightService.saveGantt(ganttInfo);
        return ResponseResult.success(ganttInfo);
    }

    /**
     * 根据id查询航班时刻表信息
     * @return
     */
    @GetMapping("getFlightById")
    @ApiOperation("根据id查询航班时刻表信息")
    public ResponseResult getFlightById(
            @RequestParam @ApiParam("想定ID") String simulationKey,
            @RequestParam @ApiParam("航班时刻表ID") String ganttId
    ) {
        List<Flight> allFlight = flightService.getAllFlight(simulationKey);
        for (Flight flight : allFlight) {
            if(ganttId.equals(flight.getFlightId())){
                return  ResponseResult.success(flight);
            }
        }
        return ResponseResult.success(allFlight);
    }

    @DeleteMapping("deleteFlightById")
    @ApiOperation("根据id删除航班时刻表数据")
    public ResponseResult deleteFlightById(@RequestParam @ApiParam("航班时刻表数据id") String flightId,
                                           @RequestParam @ApiParam("航班计划表id") String parentId){
        Flight flight = flightService.deleteFlightById(flightId, parentId);
        if(flight != null){
            return ResponseResult.success("删除成功");
        }else {
            return ResponseResult.success("删除失败");
        }



    }

}
