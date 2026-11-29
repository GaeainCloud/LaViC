package com.gaea.annotation;


import java.lang.annotation.Documented;
import java.lang.annotation.ElementType;
import java.lang.annotation.Retention;
import java.lang.annotation.RetentionPolicy;
import java.lang.annotation.Target;
import com.gaea.log.*;
import com.gaea.log.Module;

/**
 * 操作日志注解
 * 用于标记需要记录操作详情的方法
 */
@Target(ElementType.METHOD)
@Retention(RetentionPolicy.RUNTIME)
@Documented
public @interface LogMethodOperation {
    /**
     * 操作类型
     */
    ModuleAction action();


    /**
     * 模块名称
     */
    Module module();
} 