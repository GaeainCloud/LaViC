package com.gaea.util;

import net.schmizz.sshj.SSHClient;
import net.schmizz.sshj.common.IOUtils;
import net.schmizz.sshj.connection.channel.direct.Session;
import net.schmizz.sshj.transport.verification.PromiscuousVerifier; // 用于测试，生产环境需替换
import net.schmizz.sshj.userauth.keyprovider.KeyProvider; // 如果使用密钥认证

import java.io.IOException;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.TimeUnit;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * 通过 SSH 获取远程 Linux 服务器系统监控信息的工具类。
 * 包括 CPU 使用率、内存使用情况和聚合后的磁盘使用情况。
 */
public class SystemMonitorUtil {

    private static final int DEFAULT_SSH_PORT = 22;
    private static final int COMMAND_TIMEOUT_SECONDS = 15; // 命令执行超时时间 (秒)

    // 私有构造函数防止实例化
    private SystemMonitorUtil() {}

    /**
     * 获取远程 Linux 服务器的 CPU、内存和聚合磁盘的监控信息。
     *
     * @param host     服务器 IP 或主机名
     * @param user     SSH 用户名
     * @param password SSH 密码 (强烈建议在生产环境中使用密钥认证替代)
     * @return 一个嵌套 Map，包含 "cpu", "memory", "disk" 的信息。
     *         如果连接失败或发生严重错误，返回 null。
     *         如果部分信息获取失败，对应键的值会是一个包含 "error" 信息的 Map。
     */
    public static Map<String, Map<String, Object>> getServerMonitorInfo(String host, String user, String password) {
        Map<String, Map<String, Object>> monitorInfo = new HashMap<>();

        try (SSHClient ssh = setupSshConnection(host, DEFAULT_SSH_PORT, user, password)) {
//            System.out.println("SSH connection established successfully to " + host);

            // 1. 获取 CPU 信息 (使用率和核心数)
            Map<String, Object> cpuInfo = fetchCpuInfo(ssh); // <-- 调用修改后的方法
            monitorInfo.put("cpu", cpuInfo != null ? cpuInfo : createCpuErrorMap("Failed to get CPU info")); // <-- 使用特定的 CPU 错误 Map
//            System.out.println("Fetched CPU info: " + (cpuInfo != null && !cpuInfo.containsKey("error") ? "Success" : "Failure/Error"));


            // 2. 获取内存信息
            Map<String, Object> memoryInfo = fetchMemoryUsage(ssh);
            monitorInfo.put("memory", memoryInfo != null ? memoryInfo : createMemoryErrorMap("Failed to get Memory info")); // <-- 使用特定的 Memory 错误 Map
//            System.out.println("Fetched Memory info: " + (memoryInfo != null && !memoryInfo.containsKey("error") ? "Success" : "Failure/Error"));


            // 3. 获取聚合磁盘信息
            Map<String, Object> diskInfo = fetchDiskUsageAggregate(ssh);
            monitorInfo.put("disk", diskInfo != null ? diskInfo : createDiskErrorMap("Failed to get Disk info")); // <-- 使用特定的 Disk 错误 Map
//            System.out.println("Fetched Disk info: " + (diskInfo != null && !diskInfo.containsKey("error") ? "Success" : "Failure/Error"));


        } catch (IOException e) {
            System.err.println("FATAL: Error connecting to or communicating with " + host + ": " + e.getMessage());
            return null;
        } catch (Exception e) {
            System.err.println("FATAL: An unexpected error occurred for host " + host + ": " + e.getMessage());
            return null;
        }

        return monitorInfo;
    }

    // --- 私有辅助方法：获取具体信息 ---

    /**
     * 通过 SSH 获取 CPU 使用率和核心数。
     * @param ssh 已建立的 SSHClient 连接
     * @return 包含 "usagePercent" (double) 和 "coreCount" (int) 的 Map,
     *         或包含 "error" (String) 键的 Map 表示失败。
     */
    private static Map<String, Object> fetchCpuInfo(SSHClient ssh) { // <-- 重命名方法
        String usageCommand = "top -bn1 | grep 'Cpu(s)' | sed 's/.*, *\\([0-9.]*\\)%* id.*/\\1/' | awk '{print 100 - $1}'";
        String coreCommand = "nproc"; // 命令获取核心数
        Map<String, Object> cpuData = new HashMap<>();
        Double usage = null; // Use Double object to track success
        Integer coreCount = null; // Use Integer object to track success
        List<String> errors = new ArrayList<>(); // Collect errors

        // 1. 获取 CPU 使用率
        try {
            String usageResult = executeRemoteCommand(ssh, usageCommand);
            if (usageResult != null && !usageResult.trim().isEmpty()) {
                usage = Double.parseDouble(usageResult.trim());
            } else {
                errors.add("Empty result from CPU usage command");
            }
        } catch (IOException | NumberFormatException e) {
            errors.add("Error executing/parsing CPU usage command: " + e.getMessage());
        } catch (Exception e) {
            errors.add("Unexpected error fetching CPU usage: " + e.getMessage());
        }

        // 2. 获取 CPU 核心数
        try {
            String coreResult = executeRemoteCommand(ssh, coreCommand);
            if (coreResult != null && !coreResult.trim().isEmpty()) {
                coreCount = Integer.parseInt(coreResult.trim());
            } else {
                errors.add("Empty result from CPU core command (nproc)");
            }
        } catch (IOException | NumberFormatException e) {
            errors.add("Error executing/parsing CPU core command (nproc): " + e.getMessage());
        } catch (Exception e) {
            errors.add("Unexpected error fetching CPU cores: " + e.getMessage());
        }

        // 3. 组合结果或错误
        if (!errors.isEmpty()) {
            // 如果有任何错误
//            System.err.println("Failed to get full CPU info: " + String.join("; ", errors));
            return createCpuErrorMap("Failed to get full CPU info: " + String.join("; ", errors));
        } else {
            // 两个都成功 (usage 和 coreCount 都不为 null)
            cpuData.put("usagePercent", usage);
            cpuData.put("coreCount", coreCount); // <-- 添加核心数
            return cpuData;
        }
    }


    /**
     * 通过 SSH 获取内存使用情况。
     * @param ssh 已建立的 SSHClient 连接
     * @return 包含 "totalGB", "usedGB", "availableGB", "buffCacheGB", "usagePercent" (double) 的 Map,
     *         或包含 "error" (String) 键的 Map 表示失败。
     */
    private static Map<String, Object> fetchMemoryUsage(SSHClient ssh) {
        String command = "free -m";
        Map<String, Object> memoryData = new HashMap<>();
        try {
            String result = executeRemoteCommand(ssh, command);
            if (result != null && !result.trim().isEmpty()) {
                Pattern memPattern = Pattern.compile("^内存：\\s+(\\d+)\\s+(\\d+)\\s+(\\d+)\\s+(\\d+)\\s+(\\d+)\\s+(\\d+)", Pattern.MULTILINE);
                Matcher matcher = memPattern.matcher(result);
                if (matcher.find()) {
                    double totalMB = Double.parseDouble(matcher.group(1));
                    double buffCacheMB = Double.parseDouble(matcher.group(5));
                    double availableMB = Double.parseDouble(matcher.group(6));
                    double usedMB = totalMB - availableMB; // Used = Total - Available
                    double usagePercent = (totalMB > 0) ? (usedMB / totalMB) * 100.0 : 0.0;

                    memoryData.put("totalGB", totalMB / 1024.0);
                    memoryData.put("usedGB", usedMB / 1024.0);
                    memoryData.put("availableGB", availableMB / 1024.0);
                    memoryData.put("buffCacheGB", buffCacheMB / 1024.0);
                    memoryData.put("usagePercent", usagePercent);
                    return memoryData;
                } else {
//                    System.err.println("Could not parse 'free -m' output using regex. Check format (Expected line starting with '内存：' followed by 6 numbers).");
                    return createMemoryErrorMap("Could not parse 'free -m' output");
                }
            } else {
//                System.err.println("Memory command returned null or empty result.");
                return createMemoryErrorMap("Empty result from Memory command");
            }
        } catch (IOException | NumberFormatException e) {
            System.err.println("Error executing/parsing Memory command: " + e.getMessage());
            return createMemoryErrorMap("Error fetching/parsing Memory: " + e.getMessage());
        } catch (Exception e) {
            System.err.println("Unexpected error fetching Memory usage: " + e.getMessage());
            return createMemoryErrorMap("Unexpected Memory error: " + e.getMessage());
        }
    }

    /**
     * 通过 SSH 获取聚合后的磁盘使用情况。
     * @param ssh 已建立的 SSHClient 连接
     * @return 包含 "totalGB", "usedGB", "availableGB", "usagePercent" (double) 的 Map,
     *         或包含 "error" (String) 键的 Map 表示失败。
     */
    private static Map<String, Object> fetchDiskUsageAggregate(SSHClient ssh) {
        // 即使 df 遇到未连接的挂载点（如 /tmp/fuse）会输出错误，我们仍然读取标准输出中的有效数据
        String command = "df -kP";
        long totalKB = 0;
        long usedKB = 0;
        long availableKB = 0;
        boolean partitionFound = false;

        try {
            // 对于 df 命令，即使有错误（如未连接的挂载点），我们仍然尝试读取 stdout
            // 因为 df 可能会在 stderr 输出错误，但在 stdout 中仍然有有效数据
            String result = executeRemoteCommandIgnoreErrors(ssh, command);
            if (result != null && !result.trim().isEmpty()) {
                String[] lines = result.trim().split("\\r?\\n");
                if (lines.length >= 2) {
                    for (int i = 1; i < lines.length; i++) {
                        String line = lines[i].trim();
                        String[] parts = line.split("\\s+");
                        if (parts.length >= 6 &&
                                (parts[0].startsWith("/dev/sd") || parts[0].startsWith("/dev/hd") ||
                                        parts[0].startsWith("/dev/vd") || parts[0].startsWith("/dev/nvme") ||
                                        parts[0].startsWith("/dev/mapper"))) {
                            try {
                                totalKB += Long.parseLong(parts[1]);
                                usedKB += Long.parseLong(parts[2]);
                                availableKB += Long.parseLong(parts[3]);
                                partitionFound = true;
                            } catch (NumberFormatException e) {
                                System.err.println("Skipping disk line due to number format error: " + line);
                            }
                        }
                    }
                } else {
//                    System.err.println("Unexpected 'df -kP' output format (less than 2 lines).");
                    return createDiskErrorMap("Unexpected 'df -kP' output format");
                }

                if (partitionFound && totalKB > 0) {
                    Map<String, Object> diskData = new HashMap<>();
                    double usagePercent = ((double) usedKB / totalKB) * 100.0;
                    diskData.put("totalGB", totalKB / (1024.0 * 1024.0));
                    diskData.put("usedGB", usedKB / (1024.0 * 1024.0));
                    diskData.put("availableGB", availableKB / (1024.0 * 1024.0));
                    diskData.put("usagePercent", usagePercent);
                    return diskData;
                } else {
//                    System.err.println("No suitable disk partitions found for aggregation or total size is zero based on filter.");
                    return createDiskErrorMap("No suitable disk partitions found");
                }
            } else {
//                System.err.println("Disk command returned null or empty result.");
                return createDiskErrorMap("Empty result from Disk command");
            }
        } catch (IOException e) {
            System.err.println("Error executing/parsing Disk command: " + e.getMessage());
            return createDiskErrorMap("Error fetching/parsing Disk: " + e.getMessage());
        } catch (Exception e) {
            System.err.println("Unexpected error fetching Disk usage: " + e.getMessage());
            return createDiskErrorMap("Unexpected Disk error: " + e.getMessage());
        }
    }


    // --- SSH 连接和命令执行辅助方法 (保持不变) ---
    private static SSHClient setupSshConnection(String host, int port, String user, String password) throws IOException {
        SSHClient ssh = new SSHClient();
        ssh.addHostKeyVerifier(new PromiscuousVerifier()); // 测试用
        ssh.connect(host, port);
        ssh.authPassword(user, password);
        return ssh;
    }

    private static String executeRemoteCommand(SSHClient ssh, String command) throws IOException {
        if (ssh == null || !ssh.isAuthenticated()) {
//            System.err.println("SSH client is null or not authenticated. Cannot execute command.");
            return null;
        }
        try (Session session = ssh.startSession()) {
            final Session.Command cmd = session.exec(command);
            cmd.join(COMMAND_TIMEOUT_SECONDS, TimeUnit.SECONDS);
            Integer exitStatus = cmd.getExitStatus();
            if (exitStatus == null) {
//                System.err.println("Command '" + command + "' timed out.");
                return null;
            } else if (exitStatus != 0) {
//                System.err.println("Command '" + command + "' failed with exit status: " + exitStatus);
                String errorOutput = IOUtils.readFully(cmd.getErrorStream()).toString();
                if (!errorOutput.trim().isEmpty()){ System.err.println("Error Stream: " + errorOutput);}
                return null;
            } else {
                return IOUtils.readFully(cmd.getInputStream()).toString();
            }
        } catch (IOException e) {
            System.err.println("IOException during command execution ('" + command + "'): " + e.getMessage());
            throw e;
        }
    }

    /**
     * 执行远程命令，即使退出状态非零也尝试读取标准输出。
     * 这对于某些命令（如 df）很有用，即使遇到错误（如未连接的挂载点），
     * 标准输出中仍可能包含有效数据。
     * 
     * @param ssh 已建立的 SSHClient 连接
     * @param command 要执行的命令
     * @return 标准输出内容，如果超时或连接失败则返回 null
     * @throws IOException 如果发生 IO 错误
     */
    private static String executeRemoteCommandIgnoreErrors(SSHClient ssh, String command) throws IOException {
        if (ssh == null || !ssh.isAuthenticated()) {
            return null;
        }
        try (Session session = ssh.startSession()) {
            final Session.Command cmd = session.exec(command);
            cmd.join(COMMAND_TIMEOUT_SECONDS, TimeUnit.SECONDS);
            Integer exitStatus = cmd.getExitStatus();
            if (exitStatus == null) {
                // 超时
                return null;
            }
            
            // 读取标准输出（即使退出状态非零）
            String stdout = IOUtils.readFully(cmd.getInputStream()).toString();
            
            // 读取并记录错误输出（但不阻止返回标准输出）
            String errorOutput = IOUtils.readFully(cmd.getErrorStream()).toString();
            if (!errorOutput.trim().isEmpty()) {
                // 检查是否为已知的可忽略错误（如未连接的挂载点）
                if (isIgnorableError(errorOutput)) {
                    // 静默处理已知的可忽略错误，不输出到控制台
                    // 这些错误不影响数据获取，只是某些挂载点无法访问
                } else {
                    // 对于未知错误，仍然输出以便调试
                    System.err.println("Error Stream (ignored): " + errorOutput.trim());
                }
            }
            
            // 如果标准输出不为空，返回它（即使退出状态非零）
            if (stdout != null && !stdout.trim().isEmpty()) {
                return stdout;
            }
            
            // 如果标准输出为空且退出状态非零，返回 null
            return null;
        } catch (IOException e) {
            System.err.println("IOException during command execution ('" + command + "'): " + e.getMessage());
            throw e;
        }
    }

    /**
     * 判断错误是否为已知的可忽略错误。
     * 这些错误通常是由于某些挂载点（如 /tmp/fuse）未连接导致的，
     * 不影响主要数据的获取。
     * 
     * @param errorOutput 错误输出内容
     * @return 如果是可忽略的错误返回 true，否则返回 false
     */
    private static boolean isIgnorableError(String errorOutput) {
        if (errorOutput == null || errorOutput.trim().isEmpty()) {
            return false;
        }
        String error = errorOutput.toLowerCase();
        // 检查是否为挂载点相关的已知错误
        return error.contains("传输端点尚未连接") ||  // 中文错误信息
               error.contains("transport endpoint is not connected") ||  // 英文错误信息
               error.contains("/tmp/fuse") ||  // 特定的挂载点
               (error.contains("df:") && error.contains("transport endpoint"));  // df 命令的挂载点错误
    }


    // --- 辅助方法：创建包含错误信息的 Map (已移除，现在 fetch 方法直接返回错误 Map) ---
    // public static Map<String, Object> createErrorMap(String message) { ... }


    // --- 辅助方法：创建特定类型的错误 Map ---
    private static Map<String, Object> createCpuErrorMap(String message) {
        Map<String, Object> errorMap = new HashMap<>();
        errorMap.put("error", message);
        errorMap.put("usagePercent", 0.0);
        errorMap.put("coreCount", 0); // 添加核心数默认值
        return errorMap;
    }

    public static Map<String, Object> createMemoryErrorMap(String message) {
        Map<String, Object> errorMap = new HashMap<>();
        errorMap.put("error", message);
        errorMap.put("usagePercent", 0.0);
        errorMap.put("totalGB", 0.0);
        errorMap.put("usedGB", 0.0);
        errorMap.put("availableGB", 0.0);
        errorMap.put("buffCacheGB", 0.0);
        return errorMap;
    }

    private static Map<String, Object> createDiskErrorMap(String message) {
        Map<String, Object> errorMap = new HashMap<>();
        errorMap.put("error", message);
        errorMap.put("usagePercent", 0.0);
        errorMap.put("totalGB", 0.0);
        errorMap.put("usedGB", 0.0);
        errorMap.put("availableGB", 0.0);
        return errorMap;
    }

    // --- Main 方法用于演示和测试 ---
    public static void main(String[] args) {
        // --- !!! 请务必替换为你的实际服务器信息 !!! ---
        String host = System.getenv().getOrDefault("DOCKER_MONITOR_IP", "127.0.0.1");
        String user = "node1";      // 例如: "root" or "your_user"
        String password = "REPLACE_WITH_SSH_PASSWORD";  // 你的 SSH 密码

//        System.out.println("Attempting to connect to " + host + " as " + user + "...");

        Map<String, Map<String, Object>> monitorInfo = getServerMonitorInfo(host, user, password);

        if (monitorInfo == null) {
//            System.out.println("\nFailed to establish connection or critical error occurred.");
            return;
        }

        System.out.println("\n--- Server Monitor Information ---");

//        // 打印内存信息
//        Map<String, Object> memory = monitorInfo.getOrDefault("memory", createMemoryErrorMap("Memory data missing"));
//        System.out.println("\n内存 (Memory):");
//        if (memory.containsKey("error")) {
//            System.out.println("  Error: " + memory.get("error"));
//        } else {
//            System.out.printf("  使用率 (Usage): %.1f%%\n", memory.getOrDefault("usagePercent", 0.0));
//            System.out.printf("  总容量 (Total): %.2f GB\n", memory.getOrDefault("totalGB", 0.0));
//            System.out.printf("  已用 (Used): %.2f GB\n", memory.getOrDefault("usedGB", 0.0));
//            System.out.printf("  剩余 (Available): %.2f GB\n", memory.getOrDefault("availableGB", 0.0));
//            System.out.printf("  缓存 (Buff/Cache): %.2f GB\n", memory.getOrDefault("buffCacheGB", 0.0));
//        }

        // 打印 CPU 信息
        Map<String, Object> cpu = monitorInfo.getOrDefault("cpu", createCpuErrorMap("CPU data missing"));
        System.out.println("\nCPU:");
        if (cpu.containsKey("error")) {
            System.out.println("  Error: " + cpu.get("error"));
        } else {
            System.out.printf("  使用率 (Usage): %.1f%%\n", cpu.getOrDefault("usagePercent", 0.0));
            // 添加核心数打印，并处理可能的类型转换
            Object coreCountObj = cpu.get("coreCount");
            if (coreCountObj instanceof Integer) {
                System.out.printf("  总核数 (Cores): %d\n", (Integer) coreCountObj);
            } else {
                System.out.println("  总核数 (Cores): N/A"); // 如果获取失败或类型不对
            }
        }

        // 打印聚合磁盘信息
//        Map<String, Object> disk = monitorInfo.getOrDefault("disk", createDiskErrorMap("Disk data missing"));
//        System.out.println("\n硬盘 (Disk - Aggregated):");
//        if (disk.containsKey("error")) {
//            System.out.println("  Error: " + disk.get("error"));
//        } else {
//            System.out.printf("  使用率 (Usage): %.1f%%\n", disk.getOrDefault("usagePercent", 0.0));
//            System.out.printf("  总容量 (Total): %.2f GB\n", disk.getOrDefault("totalGB", 0.0));
//            System.out.printf("  已用 (Used): %.2f GB\n", disk.getOrDefault("usedGB", 0.0));
//            System.out.printf("  剩余 (Available): %.2f GB\n", disk.getOrDefault("availableGB", 0.0));
//        }

        System.out.println("\n---------------------------------");
    }
}
