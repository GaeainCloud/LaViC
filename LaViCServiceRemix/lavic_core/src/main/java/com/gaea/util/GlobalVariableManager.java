package com.gaea.util;

import com.gaea.doe.dto.DoeProgress;
import com.gaea.util.redis.RedisData;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.Future;

/**
 * GlobalVariableManager
 * <p>
 *
 * @author LRR
 * @since 2025/3/17
 */
public class GlobalVariableManager {
    /**
     * * redis线程
     */
    public static List<RedisData> redis = new ArrayList<>();

    /**
     * future线程
     */
    public static Map<String, Future> futureList = new HashMap<String, Future>();

    /**
     * * 启动的数量
     */
    public static int runningCount = 0;

    /**
     * 运行总数量
     */
    public static int doeInstTotalCount= 0;


    /**
     * doe下配置的状态
     */
    public static Map<String, String> doeInstStatues = new HashMap<String, String>();

//    /**
//     * 启动进度
//     */
//    public static List<DoeProgress> doeProgress = new ArrayList<>();
//
//    /**
//     * 获取启动进度
//     *
//     * @return list list
//     */
//    public static List<DoeProgress> initDoeProgress() {
//        doeProgress.clear();
//        DoeProgress gaeactor= new DoeProgress("引擎",false);
//        DoeProgress agentData= new DoeProgress("发送AgentData与运行样式",false);
//        DoeProgress doctrines= new DoeProgress("发送条令",false);
//        DoeProgress formation= new DoeProgress("发送编队",false);
//        DoeProgress doe= new DoeProgress("发送DoE",false);
//        DoeProgress start= new DoeProgress("启动",false);
//        doeProgress.add(gaeactor);
//        doeProgress.add(agentData);
//        doeProgress.add(doctrines);
//        doeProgress.add(formation);
//        doeProgress.add(doe);
//        doeProgress.add(start);
//        return doeProgress;
//    }
}
