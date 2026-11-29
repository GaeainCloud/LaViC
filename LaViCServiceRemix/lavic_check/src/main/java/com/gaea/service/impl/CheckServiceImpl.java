package com.gaea.service.impl;


import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.check.pojo.*;
import com.gaea.service.CheckService;
import com.gaea.user.pojo.LoginUser;

import com.gaea.util.CommonUtil;
import com.gaea.util.DockerClientUtils;
import com.gaea.util.SystemMonitorUtil;
import com.github.dockerjava.api.DockerClient;
import com.github.dockerjava.api.model.Container;
import com.github.dockerjava.api.model.ContainerPort;
import org.springframework.beans.BeanUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.stereotype.Service;
import org.springframework.web.servlet.mvc.method.annotation.SseEmitter;

import java.util.*;
import java.util.concurrent.*;
import java.util.stream.Collectors;

import org.slf4j.Logger;
import org.slf4j.LoggerFactory;

import javax.xml.stream.events.Comment;

/**
 * The type Check service.
 */
@Service
public class CheckServiceImpl implements CheckService {

    private static final Logger logger = LoggerFactory.getLogger(CheckServiceImpl.class);

    @Autowired
    private DockerClientUtils clientUtils;
    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private CommonUtil commonUtil;


    // 使用固定大小的线程池调度器
    private ScheduledExecutorService scheduler = Executors.newScheduledThreadPool(100); // 修改为多线程

    // 用于跟踪 SseEmitter 及其对应的定时任务的 Map
    private final Map<SseEmitter, ScheduledFuture<?>> emitterTasks = new ConcurrentHashMap<>();


    /**
     * 获取当前登录的用户
     *
     * @param userId
     * @return
     */
    public LoginUser getLoginUser(String userId) {
        try {
            return mongoTemplate.findById(userId, LoginUser.class);
        } catch (IllegalArgumentException e) {
            e.printStackTrace();
            return null;
        }
    }


    /**
     * 启动监控任务
     */
    @Override
    public void startMonitor(String userId, SseEmitter emitter) {

        // 首次立即执行
        getAllService(userId, emitter);

        // 调度任务并获取 Future 对象
        ScheduledFuture<?> future = scheduler.scheduleAtFixedRate(
                () -> getAllService(userId, emitter),
                0, 2, TimeUnit.SECONDS);

        // 存储与 emitter 关联的任务 Future
        emitterTasks.put(emitter, future);

        // 添加 SseEmitter 事件监听器，用于记录完成/错误/超时并取消任务
        emitter.onCompletion(() -> {
            ScheduledFuture<?> taskFuture = emitterTasks.remove(emitter);
            if (taskFuture != null) {
                taskFuture.cancel(false); // 尝试取消任务
            }
        });

        emitter.onError(throwable -> {
            ScheduledFuture<?> taskFuture = emitterTasks.remove(emitter);
            if (taskFuture != null) {
                taskFuture.cancel(true); // Attempt to cancel the task, interrupt if running
            }
        });

        emitter.onTimeout(() -> {
            ScheduledFuture<?> taskFuture = emitterTasks.remove(emitter);
            if (taskFuture != null) {
                taskFuture.cancel(false); // 尝试取消任务
            }
        });
    }


    /**
     * 停止监控任务
     */
    @Override
    public void stopMonitor() {
        // 这个方法现在不那么关键，因为任务会在 emitter 完成/出错时被取消
        // 然而，我们可以在这里添加逻辑来取消所有剩余任务并关闭调度器
        // scheduler.shutdownNow(); // 或者 shutdown()
        // emitterTasks.clear();
    }


    /**
     * 获取所有服务
     *
     * @return
     */
    private void getAllService(String userId, SseEmitter emitter) {

        ServerMetrics serverMetrics = new ServerMetrics();

        List<String> warningInfo = serverMetrics.getWarningInfo();

        //创建要返回的服务信息列表
        List<LavicService> lavicContainers = new ArrayList<LavicService>();

        //判断用户是否使用Doe
        LoginUser loginUser = getLoginUser(userId);
        Boolean useDoe = loginUser.getUseDoe();

        //连接Docker服务器
        DockerClient client = clientUtils.connectDocker();

        //获取所有需要查询的服务
        List<String> services;
        if (useDoe) {
            services = clientUtils.getService();
        } else {
            services = clientUtils.getNoDoEService();
        }


        //查询所有启动的容器
        List<Container> containers = clientUtils.getContainers(client);


        //获取所有的容器名
        List<String> dockerName = new ArrayList<String>();

        //再多有启动的容器中获取需要查询的容器的信息
        for (Container container : containers) {
            String[] names = container.getNames();
            List<String> namelist = Arrays.asList(names);
            LavicService lavicService = new LavicService();
            BeanUtils.copyProperties(container, lavicService);
            if (services.containsAll(namelist)) {
                lavicContainers.add(lavicService);
                dockerName.add(names[0]);
                SharedMemoryInfo sharedMemoryUsage = clientUtils.getSharedMemoryUsage(client, lavicService.getId());

                if (sharedMemoryUsage != null) {
                    String usagePercentStr = sharedMemoryUsage.getUsagePercent();

                    double usagePercent = Double.parseDouble(usagePercentStr.replace("%", "").trim());
                    if (usagePercent > 90) {
                        serverMetrics.setStatus(true);
                        warningInfo.add("服务" + lavicService.getNames() + "共享内存已使用超过 90%, 重启容器后可释放！");
                    }
                }

                lavicService.setSharedMemoryInfo(sharedMemoryUsage);
            }
        }

        //获取未启动的容器信息
        List<String> result = services.stream()
                .filter(item -> !dockerName.contains(item))
                .collect(Collectors.toList());


        for (String s : result) {
            LavicService lavicService = new LavicService();
            lavicService.setNames(new String[]{s});
            lavicService.setState("none");
            lavicContainers.add(lavicService);
        }

        serverMetrics = getAllMonitorInfo(serverMetrics); // 注意：这里会再次调用 SSH，也许可以合并？

        serverMetrics.setLavicServiceInfo(lavicContainers);

        // 尝试发送数据
        try {
            emitter.send(serverMetrics);
        } catch (Exception e) {
            ScheduledFuture<?> taskFuture = emitterTasks.remove(emitter);
            if (taskFuture != null) {
                taskFuture.cancel(true); // 使用 true 确保任务被中断
            }
        }

    }

    /**
     * 获取指定服务器的 内存、cpu、磁盘信息
     *
     * @param serverMetrics
     * @return
     */
    private ServerMetrics getAllMonitorInfo(ServerMetrics serverMetrics) {
        List<String> warningInfo = serverMetrics.getWarningInfo();

        String host = commonUtil.monitorIp;
        String user = commonUtil.serverUsername;      // 例如: "root" or "your_user"
        String password = commonUtil.serverPwd;  // 你的 SSH 密码

        // 调用主方法获取所有监控信息
        Map<String, Map<String, Object>> monitorInfo = SystemMonitorUtil.getServerMonitorInfo(host, user, password);

        // 检查返回结果并打印
        if (monitorInfo == null) {
            System.out.println("Failed to establish connection or critical error occurred.");
            return null;
        }


        // 打印内存信息
        Map<String, Object> memory = monitorInfo.getOrDefault("memory", SystemMonitorUtil.createMemoryErrorMap("Memory data missing"));
        if (memory.containsKey("error")) {
            System.out.println("  Error: " + memory.get("error"));
        } else {
            MemoryInfo memoryInfo = new MemoryInfo();
            Object usagePercentStr = memory.getOrDefault("usagePercent", 0.0);
            double usagePercent = Double.parseDouble(usagePercentStr.toString());
            // 判断使用率是否大于 90%
            if (usagePercent > 90.0) {
                serverMetrics.setStatus(true);
                warningInfo.add("服务器内存不足!");
            }

            memoryInfo.setUsagePercent(String.format("%.1f%%", usagePercentStr));
            memoryInfo.setTotalGB(String.format("%.2f GB", memory.getOrDefault("totalGB", 0.0)));
            memoryInfo.setUsedGB(String.format("%.2f GB", memory.getOrDefault("usedGB", 0.0)));
            memoryInfo.setAvailableGB(String.format("%.2f GB", memory.getOrDefault("availableGB", 0.0)));
            memoryInfo.setBuffCacheGB(String.format("%.2f GB", memory.getOrDefault("buffCacheGB", 0.0)));

            serverMetrics.setMemory(memoryInfo);
        }

        // 打印 CPU 信息
        Map<String, Object> cpu = monitorInfo.getOrDefault("cpu", SystemMonitorUtil.createMemoryErrorMap("CPU data missing"));
        if (cpu.containsKey("error")) {
            System.out.println("  Error: " + cpu.get("error"));
        } else {
            CpuInfo cpuInfo = new CpuInfo();

            Object usagePercentStr = cpu.getOrDefault("usagePercent", 0.0);
            double usagePercent = Double.parseDouble(usagePercentStr.toString().trim());
            // 判断使用率是否大于 90% 有错吗
            if (usagePercent > 90.0) {
                serverMetrics.setStatus(true);
                warningInfo.add("服务器CPU不足!");
            }

            cpuInfo.setUsagePercent(String.format("%.1f%%", usagePercentStr));

            Object coreCountObj = cpu.get("coreCount");
            if (coreCountObj instanceof Integer) {
                cpuInfo.setCoreCount((Integer) coreCountObj);
            } else {
                cpuInfo.setCoreCount(0);
            }

            serverMetrics.setCpu(cpuInfo);
        }

        // 打印聚合磁盘信息
        Map<String, Object> disk = monitorInfo.getOrDefault("disk", SystemMonitorUtil.createMemoryErrorMap("Disk data missing"));
        if (disk.containsKey("error")) {
            System.out.println("  Error: " + disk.get("error"));
        } else {
            DiskInfo diskInfo = new DiskInfo();
            Object usagePercentStr = disk.getOrDefault("usagePercent", 0.0);
            double usagePercent = Double.parseDouble(usagePercentStr.toString().trim());
            // 判断使用率是否大于 90% 有错吗
            if (usagePercent > 90.0) {
                serverMetrics.setStatus(true);
                warningInfo.add("服务器磁盘不足!");
            }

            diskInfo.setUsagePercent(String.format("%.1f%%", usagePercentStr));
            diskInfo.setTotalGB(String.format("%.2f GB", disk.getOrDefault("totalGB", 0.0)));
            diskInfo.setUsedGB(String.format("%.2f GB", disk.getOrDefault("usedGB", 0.0)));
            diskInfo.setAvailableGB(String.format("%.2f GB", disk.getOrDefault("availableGB", 0.0)));

            serverMetrics.setDisk(diskInfo);
        }

        return serverMetrics;
    }


    /**
     * 重启服务
     *
     * @param serviceName
     */
    @Override
    public void restartService(String serviceName) {
        DockerClient client = clientUtils.connectDocker();
        clientUtils.restartContainer(client, serviceName);
    }


    /**
     * 获取服务日志
     *
     * @param serviceName
     */
    @Override
    public List<String> getServiceLog(String serviceName) {
        DockerClient client = clientUtils.connectDocker();
        List<String> logs = clientUtils.getLogs(client, serviceName);
        return logs;
    }
}
