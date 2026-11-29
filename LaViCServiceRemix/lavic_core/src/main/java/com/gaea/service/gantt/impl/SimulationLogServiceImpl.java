package com.gaea.service.gantt.impl;


import com.gaea.service.gantt.SimulationLogService;
import org.springframework.stereotype.Service;

import javax.annotation.PostConstruct;
import java.io.BufferedWriter;
import java.io.File;
import java.io.FileWriter;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.List;
import java.util.concurrent.Executors;
import java.util.concurrent.ScheduledExecutorService;
import java.util.concurrent.TimeUnit;

@Service
public class SimulationLogServiceImpl implements SimulationLogService {

    private final String filePath = "D:\\allData\\simulationLog\\logfile.log"; // 实际的文件路径
    @PostConstruct
    public void init() {
        start(); // 调用start方法启动定时任务
    }

    @Override
    public String saveSimulationLog(String simulationLog) {

        try (BufferedWriter writer = new BufferedWriter(new FileWriter(filePath, true))) {
            writer.write(simulationLog);
            writer.newLine();
        } catch (IOException e) {
            e.printStackTrace();
        }
        return simulationLog;
    }

    public void cleanOldLogs() {
        File file = new File(filePath);
        if (!file.exists()) {
            return;
        }

        long sevenDaysAgo = System.currentTimeMillis() - 7 * 24 * 60 * 60 * 1000;
        List<String> lines;
        try {
            lines = Files.readAllLines(Paths.get(filePath));
        } catch (IOException e) {
            e.printStackTrace();
            return;
        }

        StringBuilder newFileContent = new StringBuilder();
        for (String line : lines) {
            if (line.contains("timestamp")) {
                String[] parts = line.split(", timestamp='");
                if (parts.length > 1) {
                    String timestampStr = parts[1].split("'")[0];
                    long logTimestamp = Long.parseLong(timestampStr);
                    if (logTimestamp > sevenDaysAgo) {
                        newFileContent.append(line).append("\n");
                    }
                }
            }
        }

        try {
            Files.write(Paths.get(filePath), newFileContent.toString().getBytes());
        } catch (IOException e) {
            e.printStackTrace();
        }
    }

    private final ScheduledExecutorService scheduler = Executors.newSingleThreadScheduledExecutor();

    public void start() {
        scheduler.scheduleAtFixedRate(this::cleanOldLogs, 0, 1, TimeUnit.DAYS); // 每天执行一次
    }
}
