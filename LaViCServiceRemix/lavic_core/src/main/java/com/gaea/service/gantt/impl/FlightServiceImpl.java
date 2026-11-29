package com.gaea.service.gantt.impl;

import com.gaea.gantt.Flight;
import com.gaea.gantt.GanttInfo;
import com.gaea.service.gantt.FlightService;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.data.domain.PageImpl;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.domain.Pageable;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.aggregation.Aggregation;
import org.springframework.data.mongodb.core.aggregation.AggregationResults;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.ArrayList;
import java.util.List;

@Service
public class FlightServiceImpl implements FlightService {
    @Autowired
    private MongoTemplate mongoTemplate;

    /**
     * 分页查询航班时刻表信息
     *
     * @param pageNum
     * @param pageSize
     * @return
     */
    @Override
    public Page<Flight> getFlightList(String pageNum, String pageSize, String simulationKey) {


        // 计算分页起始索引
        int startIndex = (Integer.valueOf(pageNum) - 1) * Integer.parseInt(pageSize);

        // 构建聚合操作列表
        Aggregation aggregation = Aggregation.newAggregation(// 根据需要添加筛选条件
                Aggregation.match(Criteria.where("simulationKey").is(simulationKey)),
                Aggregation.unwind("flights"),
                Aggregation.replaceRoot().withValueOf("flights"),
                Aggregation.skip(startIndex),  // 跳过前面的数据，即起始索引
                Aggregation.limit(Integer.parseInt(pageSize))    // 限制返回的记录数
        );

        // 执行聚合查询
        AggregationResults<Flight> aggregationResults = mongoTemplate.aggregate(aggregation, "GanttInfo", Flight.class);

        // 获取所有结果
        List<Flight> paginatedFlights = aggregationResults.getMappedResults();

        System.out.println(paginatedFlights.size());


        // 计算符合条件的记录总数
        Aggregation countAggregation = Aggregation.newAggregation(
                Aggregation.unwind("flights"),
                Aggregation.replaceRoot().withValueOf("flights")
        );

        AggregationResults<Flight> countResults = mongoTemplate.aggregate(countAggregation, "GanttInfo", Flight.class);
        int size = countResults.getMappedResults().size();

        Pageable pageable = PageRequest.of(Integer.valueOf(pageNum) - 1, Integer.valueOf(pageSize));
        // 构建分页对象并返回
        return new PageImpl<>(paginatedFlights, pageable, size);
    }

    /**
     * 添加航班时刻表信息
     *
     * @param flight
     * @return
     */
    @Override
    public List<Flight> saveFlight(List<Flight> flight) {
        List<Flight> flights = new ArrayList<>();
        for (Flight f : flight) {
            f = mongoTemplate.save(f);
            flights.add(f);
        }
        return flights;
    }

    @Override
    public void deleteAll() {
        Query query = new Query();
        mongoTemplate.remove(query, Flight.class);
    }

    @Override
    public GanttInfo saveGantt(GanttInfo ganttInfo) {
        return mongoTemplate.save(ganttInfo);
    }

    @Override
    public List<Flight> getAllFlight(String simulationKey) {
        // 构建聚合操作列表
        Aggregation aggregation = Aggregation.newAggregation(// 根据需要添加筛选条件
                Aggregation.match(Criteria.where("simulationKey").is(simulationKey)),
                Aggregation.unwind("flights"),
                Aggregation.replaceRoot().withValueOf("flights")
        );

        // 执行聚合查询
        AggregationResults<Flight> aggregationResults = mongoTemplate.aggregate(aggregation, "GanttInfo", Flight.class);

        // 获取所有结果
        List<Flight> paginatedFlights = aggregationResults.getMappedResults();

        return paginatedFlights;
    }
    /**
     * 根据航班计划表id和时刻表id删除数据
     * @param flightId
     * @param parentId
     * @return
     */
    @Override
    public Flight deleteFlightById(String flightId, String parentId) {
        Query query = new Query();
        query.addCriteria(Criteria.where("flightId").is(flightId)
                .and("parentId").is(parentId));

        Flight flight = mongoTemplate.findOne(query, Flight.class);
        return flight;

    }
}
