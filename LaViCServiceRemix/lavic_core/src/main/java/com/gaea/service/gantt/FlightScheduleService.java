package com.gaea.service.gantt;

import com.gaea.gantt.Flight;
import com.gaea.gantt.FlightSchedule;
import org.springframework.data.domain.Page;

import java.util.List;

public interface FlightScheduleService {
    /**
     * 保存航班计划表数据
     * @param flightSchedule
     * @return
     */
    FlightSchedule saveFlightSchedule(FlightSchedule flightSchedule);


    /**
     * 根据id删除航班计划表数据，返回删除多少条数据
     * @param flightScheduleId
     * @return
     */
    int deleteFlightScheduleById(String flightScheduleId);

    /**
     * 分页查询，根据航班计划表名查询航班
     * @param pageNum
     * @param pageSize
     * @param flightScheduleName
     * @return
     */
    Page<FlightSchedule> getFlightScheduleList(String pageNum, String pageSize, String flightScheduleName);

    /**
     * 修改航班计划表数据
     * @param flightSchedule
     * @return
     */
    FlightSchedule updateFlightSchedule(FlightSchedule flightSchedule);


    /**
     * 根据parentId查询flight数据
     * @param parentId
     * @return
     */
    List<Flight> getFlightByParentId(String parentId);

    /**
     * 根据id获取航班计划表数据
     * @param id
     * @return
     */
    FlightSchedule getFlightScheduleById(String id);

    /**
     * 根据parentId和flightId获取一条flight数据
     * @param parentId
     * @param flightId
     * @return
     */
    Flight getFlightByParentIdAndFlightId(String parentId, String flightId);

    /**
     * 修改航班计划名
     * @param flightScheduleId
     * @return
     */
    FlightSchedule updateFlightScheduleNameById(String flightScheduleId,String flightScheduleName);


    /**
     * 修改航班时刻表数据
     * @param flight
     * @return
     */
    Flight updateFlightByFlightId(Flight flight);


    Flight insertFlight(Flight flight);
}
