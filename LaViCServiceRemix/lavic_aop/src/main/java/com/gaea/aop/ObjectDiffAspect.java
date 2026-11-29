package com.gaea.aop;

import com.gaea.annotation.LogMethodOperation;
import com.gaea.cmo.util.JwtUtil;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.log.Module;
import com.gaea.log.ModuleAction;
import com.gaea.log.OperateDetail;
import com.gaea.log.OperateLog;
import com.gaea.log.OperateUser;
import com.gaea.user.pojo.LoginUser;
import com.google.gson.Gson;
import org.aspectj.lang.JoinPoint;
import org.aspectj.lang.annotation.AfterReturning;
import org.aspectj.lang.annotation.Aspect;
import org.aspectj.lang.annotation.Before;
import org.aspectj.lang.annotation.Pointcut;
import org.aspectj.lang.reflect.MethodSignature;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.BeanUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.stereotype.Component;
import org.springframework.web.context.request.RequestContextHolder;
import org.springframework.web.context.request.ServletRequestAttributes;

import javax.servlet.http.HttpServletRequest;
import java.lang.reflect.Method;
import java.util.ArrayList;
import java.util.List;
import java.util.Stack;
import java.util.concurrent.ConcurrentHashMap;

import static com.gaea.log.Module.SIMULATION;
import static com.gaea.log.Module.USER;

/**
 * ObjectDiffUtil方法调用切面
 */
@Aspect
@Component
public class ObjectDiffAspect {
    @Autowired
    private MongoTemplate mongoTemplate;

    private static final Logger logger = LoggerFactory.getLogger(ObjectDiffAspect.class);
    private static final String USER_ID_HEADER = "X-UserId"; // 用户ID的请求头名称

    // 使用ConcurrentHashMap存储每个线程的LogOperation执行栈
    private static final ConcurrentHashMap<Long, Stack<List<Object>>> threadOperationStacks = new ConcurrentHashMap<>();

    /**
     * 获取模块的中文描述
     */
    private String getModuleDescription(Module module) {
        switch (module) {
            case USER:
                return "用户";
            case SIMULATION:
                return "仿真";
            // 可以添加其他模块的中文描述
            default:
                return module.name();
        }
    }

    /**
     * 定义切点：拦截ObjectDiffUtil类中的所有方法
     */
    @Pointcut("@annotation(com.gaea.annotation.LogFieldChanges)")
    public void objectDiffPointcut() {
    }


    /**
     * 方法执行后处理
     */
    @AfterReturning(pointcut = "objectDiffPointcut()", returning = "result")
    public void afterObjectDiff(JoinPoint joinPoint, Object result) {
        try {
            long threadId = Thread.currentThread().getId();
            String methodName = joinPoint.getSignature().getName();


            if (result != null) {
                Stack<List<Object>> stack = threadOperationStacks.get(threadId);
                if (stack != null && !stack.isEmpty()) {
                    stack.peek().add(result);

                }

                if (result instanceof List) {
                    List<OperateDetail> operateDetails = (List<OperateDetail>) result;
                }
            }
        } catch (Exception e) {
            logger.error("ObjectDiffUtil切面处理异常", e);
        }
    }




    /**
     * 定义切点：拦截带有LogOperation注解的方法
     */
    @Pointcut("@annotation(com.gaea.annotation.LogMethodOperation)")
    public void logOperationPointcut() {}

    /**
     * 在logOperationPointcut执行之前初始化线程
     */
    @Before("logOperationPointcut()")
    public void beforeLogOperation(JoinPoint joinPoint) {
        long threadId = Thread.currentThread().getId();
        Stack<List<Object>> stack = threadOperationStacks.computeIfAbsent(threadId, k -> new Stack<>());
        stack.push(new ArrayList<>());

    }

    /**
     * 方法执行后处理
     */
    @AfterReturning(pointcut = "logOperationPointcut()", returning = "result")
    public void afterLogOperation(JoinPoint joinPoint, Object result) {
        long threadId = Thread.currentThread().getId();
        MethodSignature signature = (MethodSignature) joinPoint.getSignature();
        Method method = signature.getMethod();
        LogMethodOperation logOperation = method.getAnnotation(LogMethodOperation.class);

        // 获取注解参数
        ModuleAction action = logOperation.action();
        com.gaea.log.Module module = logOperation.module();

        OperateLog operateLog = new OperateLog();
        operateLog.setAction(action.getDescription());
        operateLog.setModule(module.getDescription());

        // 从请求头中获取用户ID
        try {
            if (ModuleAction.LOGIN.equals(action) || ModuleAction.WECHATLOGIN.equals(action)) {
                if (result instanceof ResponseResult) {
                    ResponseResult response = (ResponseResult) result;
                    if (response.getCode()==200 && response.getData() instanceof String) {
                        String token = (String) response.getData();
                        String userId = JwtUtil.getUserId(token); // 你的 JWT 工具类

                        LoginUser user = mongoTemplate.findById(userId, LoginUser.class);
                        OperateUser operateUser = new OperateUser();
                        BeanUtils.copyProperties(user, operateUser);
                        operateLog.setUserInfo(operateUser);
                    }
                }


            }else {
                ServletRequestAttributes attributes = (ServletRequestAttributes) RequestContextHolder.getRequestAttributes();
                if (attributes != null) {
                    HttpServletRequest request = attributes.getRequest();
                    String userId = request.getHeader(USER_ID_HEADER);
                    if (userId != null && !userId.isEmpty()) {
                        LoginUser user = mongoTemplate.findById(userId, LoginUser.class);
                        OperateUser operateUser = new OperateUser();
                        BeanUtils.copyProperties(user, operateUser);
                        operateLog.setUserInfo(operateUser);

                    } else {
                        logger.warn("请求头中未找到用户ID");
                    }
                }
            }
        } catch (Exception e) {
            logger.error("获取用户ID时发生错误", e);
        }

        String methodName = method.getName();


        // 获取当前LogOperation执行过程中收集的所有ObjectDiff结果
        List<OperateDetail> operateDetails = new ArrayList<>();
        Stack<List<Object>> stack = threadOperationStacks.get(threadId);
        if (stack != null && !stack.isEmpty()) {
            List<Object> currentOperationResults = stack.pop();


            // 处理所有ObjectDiff的结果
            for (Object diffResult : currentOperationResults) {
                if (diffResult instanceof List) {
                    List<OperateDetail> details = (List<OperateDetail>) diffResult;
                    operateDetails.addAll(details);
                }
            }

            operateLog.setDetails(operateDetails);
            // 如果栈为空，从Map中移除该线程的栈
            if (stack.isEmpty()) {
                threadOperationStacks.remove(threadId);
            }
        }
        mongoTemplate.save(operateLog,"OperateLog");
    }
} 