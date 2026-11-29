package com.gaea.gantt;

import lombok.Data;
import org.springframework.data.annotation.Id;
@Data
public class FlightInt {
    @Id
    private int flightId;
    private String date;
    private String flightNumber;
    private String depArrFlag;
    private String flightDepArrType;
    private String planeNum;
    private String planeType;
    private String flightClass;
    private String flightLeg;
    private String flightStartPlace;
    private String flightEndPlace;
    private String aheadTimeLen;
    private String planDateTimeTakeOff_ahead_timestamp;
    private String planDateTimeTakeOff;
    private String planDateTimeTakeOff_timestamp;
    private String expectedDateTimeTakeOff;
    private String realityDateTimeTakeOff;
    private String planDateTimeLanding_ahead_timestamp;
    private String planDateTimeLanding;
    private String planDateTimeLanding_timestamp;
    private String expectedDateTimeLanding;
    private String realityDateTimeLanding;
    private String planDateTimeLanding_behind_timestamp;
    private String behindTimeLen;
    private String delay;
    private String seat;
    private String terminal;
    private String runway;

    /**
     * 用来区分不同航班计划表数据下的航班时刻数据
     */
    private String parentId;

    public FlightInt(int i, Flight flight) {
    }
}
