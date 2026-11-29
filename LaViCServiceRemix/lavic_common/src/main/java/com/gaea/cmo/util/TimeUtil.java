package com.gaea.cmo.util;

import java.time.ZoneId;
import java.time.ZonedDateTime;
import java.time.format.DateTimeFormatter;

/**
 * The type Time util.
 */
public class TimeUtil {
    /**
     * Gets current time.
     *
     * @return the current time
     */
    public static String getCurrentTime() {
        ZoneId shanghaiZone = ZoneId.of("Asia/Shanghai");
        // 获取当前时间，并设置时区为上海时区
        ZonedDateTime shanghaiTime = ZonedDateTime.now(shanghaiZone);
        // 格式化时间输出
        DateTimeFormatter formatter = DateTimeFormatter.ofPattern("yyyy-MM-dd HH:mm:ss");
        String formattedTime = shanghaiTime.format(formatter);

        return formattedTime;
    }

    /**
     * Gets current time.
     *
     * @return the current time
     */
    public static String getCurrentTime(String pattern) {
        ZoneId shanghaiZone = ZoneId.of("Asia/Shanghai");
        // 获取当前时间，并设置时区为上海时区
        ZonedDateTime shanghaiTime = ZonedDateTime.now(shanghaiZone);
        // 格式化时间输出
        DateTimeFormatter formatter = DateTimeFormatter.ofPattern(pattern);
        String formattedTime = shanghaiTime.format(formatter);

        return formattedTime;
    }

    public static String getInstanceBatch() {
        ZoneId shanghaiZone = ZoneId.of("Asia/Shanghai");
        // 获取当前时间，并设置时区为上海时区
        ZonedDateTime shanghaiTime = ZonedDateTime.now(shanghaiZone);
        // 格式化时间输出
        DateTimeFormatter formatter = DateTimeFormatter.ofPattern("MMddHHmmss");
        String formattedTime = shanghaiTime.format(formatter);

        return formattedTime;

    }
}
