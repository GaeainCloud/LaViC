package com.gaea.gantt;


import com.gaea.cmo.util.SnowflakeIdGenerator;
import lombok.Data;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;

/**
 * The type Flight schedule.
 *
 * @author jiashuhang
 * @date 2024 /7/22 13:11 939航班计划表
 */
@Document(collection = "FlightSchedule")
@Data
public class FlightSchedule {
    /**
     * 唯一id
     */
    @Id
    private String flightScheduleId = SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 计划表名称
     */
    private String flightScheduleName;

    /**
     * 机场名
     */
    private String airportName;

    /**
     * 数据在minio里的链接
     */
    private String urlExcel;

    /**
     *  前端传进来数组数据的
     */
    private List<Flight> flights;

    /**
     * 更新人
     */
    private String updateUser;

    /**
     * 更新时间
     */
    private String updatedTime;

}
