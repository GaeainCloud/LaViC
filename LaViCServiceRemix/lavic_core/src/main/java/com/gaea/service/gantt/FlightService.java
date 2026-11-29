package com.gaea.service.gantt;

import com.gaea.gantt.Flight;
import com.gaea.gantt.GanttInfo;
import org.springframework.data.domain.Page;

import java.util.List;

public interface FlightService {

    /**
     * 分页查询航班时刻表信息
     * @param pageNum
     * @param pageSize
     * @return
     */
    Page<Flight> getFlightList(String pageNum, String pageSize, String simulationKey);

    List<Flight> saveFlight(List<Flight> flight);

    void deleteAll();

    GanttInfo saveGantt(GanttInfo ganttInfo);

    List<Flight> getAllFlight(String simulationKey);
    /**
     * 根据航班计划表id和时刻表id删除数据
     * @param flightId
     * @param parentId
     * @return
     */
    Flight deleteFlightById(String flightId, String parentId);
}
