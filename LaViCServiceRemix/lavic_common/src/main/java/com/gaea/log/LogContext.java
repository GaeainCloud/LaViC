package com.gaea.log;

import java.util.HashMap;
import java.util.Map;

/**
 * 日志上下文，用于在同一线程中存储和管理日志相关的状态信息
 */
public class LogContext {
    // 使用ThreadLocal存储每个线程的原始状态信息
    private static final ThreadLocal<Map<String, Object>> ORIGINAL_STATE = new ThreadLocal<>();
    
    /**
     * 设置对象的原始状态
     * @param key 对象的唯一标识
     * @param state 对象的状态信息
     */
    public static void setOriginalState(String key, Object state) {
        Map<String, Object> stateMap = ORIGINAL_STATE.get();
        if (stateMap == null) {
            stateMap = new HashMap<>();
            ORIGINAL_STATE.set(stateMap);
        }
        stateMap.put(key, state);
    }
    
    /**
     * 获取对象的原始状态
     * @param key 对象的唯一标识
     * @return 对象的状态信息
     */
    public static Object getOriginalState(String key) {
        Map<String, Object> stateMap = ORIGINAL_STATE.get();
        return stateMap != null ? stateMap.get(key) : null;
    }
    
    /**
     * 清理当前线程的上下文信息
     */
    public static void clear() {
        ORIGINAL_STATE.remove();
    }
}