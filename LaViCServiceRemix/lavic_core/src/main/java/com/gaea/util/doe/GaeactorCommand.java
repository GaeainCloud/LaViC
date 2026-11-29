package com.gaea.util.doe;

import com.gaea.cmo.util.TimeUtil;
import com.gaea.util.CommonUtil;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.Arrays;
import java.util.Map;
import java.util.concurrent.*;
import java.util.stream.Stream;

public class GaeactorCommand {

    private static final ExecutorService EXECUTOR_SERVICE = Executors.newFixedThreadPool(32);
    private static final long START_TIMEOUT_SECONDS = 30L;
    private static final long OUTPUT_DRAIN_TIMEOUT_SECONDS = 5L;
    private static final String[] RUNTIME_PROCESS_MARKERS = {
            "run_group_cmd.sh",
            "run_group_managed.sh",
            "gaeactor-hub-manager",
            "gaeactor-hub",
            "gaeactor-process-monitor",
            "SensorClusterService",
            "CommPhysicsLayerService",
            "MPAR-Service",
            "sar_runtime",
            "gaeactor-record",
            "gaeactor-environment-service"
    };

    private final ConcurrentMap<String, Process> processMap = new ConcurrentHashMap<>();
    private final ConcurrentMap<String, Future<Void>> logFutureMap = new ConcurrentHashMap<>();

    public enum StopStatus {
        STOPPED,
        ALREADY_STOPPED,
        STOP_TIMEOUT,
        STOP_FAILED
    }

    public static class GaeactorStartResult {
        private final boolean success;
        private final String logPath;
        private final String pidFile;
        private final String message;

        public GaeactorStartResult(boolean success, String logPath, String pidFile, String message) {
            this.success = success;
            this.logPath = logPath;
            this.pidFile = pidFile;
            this.message = message;
        }

        public boolean isSuccess() {
            return success;
        }

        public String getLogPath() {
            return logPath;
        }

        public String getPidFile() {
            return pidFile;
        }

        public String getMessage() {
            return message;
        }
    }

    public static class GaeactorStopResult {
        private final boolean success;
        private final StopStatus status;
        private final int exitCode;
        private final String logPath;
        private final String message;

        public GaeactorStopResult(boolean success, StopStatus status, int exitCode, String logPath, String message) {
            this.success = success;
            this.status = status;
            this.exitCode = exitCode;
            this.logPath = logPath;
            this.message = message;
        }

        public boolean isSuccess() {
            return success;
        }

        public StopStatus getStatus() {
            return status;
        }

        public int getExitCode() {
            return exitCode;
        }

        public String getLogPath() {
            return logPath;
        }

        public String getMessage() {
            return message;
        }
    }

    public GaeactorStartResult startSimpleGaeactor(String groupName, Map<String, Integer> portMap, CommonUtil commonUtil) {
        String command = buildStartCommand(groupName, portMap, commonUtil);
        System.out.println(command);
        File outputFile = createLogFile(commonUtil.gaeactorLogDir, groupName, "start");
        reapManagedProcess(groupName, 1L);

        Process process = null;
        Future<Void> future = null;
        try {
            ProcessBuilder processBuilder = new ProcessBuilder(commonUtil.shellCommand, commonUtil.shellOption, command);
            processBuilder.directory(new File(commonUtil.workDir));
            processBuilder.redirectErrorStream(true);
            process = processBuilder.start();
            future = drainProcessOutput(process, outputFile);
            processMap.put(groupName, process);
            logFutureMap.put(groupName, future);

//            waitForGroupStarted(groupName, process, commonUtil);
            return new GaeactorStartResult(true, outputFile.getAbsolutePath(), buildPidFilePath(groupName, commonUtil), "started");
        } catch (Exception e) {
            e.printStackTrace();
            processMap.remove(groupName);
            logFutureMap.remove(groupName);
            destroyProcess(process);
        }
        return null;
    }

    public GaeactorStopResult stopSimpleGaeactor(String groupName, CommonUtil commonUtil) {
        File outputFile = createLogFile(commonUtil.gaeactorLogDir, groupName, "stop");
        if (!isGroupAlive(groupName, commonUtil)) {
            cleanupPidFiles(groupName, commonUtil);
            reapManagedProcess(groupName, 5L);
            return new GaeactorStopResult(true, StopStatus.ALREADY_STOPPED, 0, outputFile.getAbsolutePath(), "group not running");
        }

        Process process = null;
        Future<Void> future = null;
        try {
            String command = commonUtil.stopScript + " " + groupName;
            ProcessBuilder processBuilder = new ProcessBuilder(commonUtil.shellCommand, commonUtil.shellOption, command);
            processBuilder.directory(new File(commonUtil.workDir));
            processBuilder.redirectErrorStream(true);
            process = processBuilder.start();
            future = drainProcessOutput(process, outputFile);

            if (!waitProcessExit(process, commonUtil.stopTimeoutSeconds)) {
                destroyProcess(process);
                boolean stoppedAfterTimeout = verifyGroupStopped(groupName, commonUtil);
                if (stoppedAfterTimeout) {
                    reapManagedProcess(groupName, 10L);
                }
                return new GaeactorStopResult(
                        stoppedAfterTimeout,
                        stoppedAfterTimeout ? StopStatus.STOPPED : StopStatus.STOP_TIMEOUT,
                        -1,
                        outputFile.getAbsolutePath(),
                        stoppedAfterTimeout ? "group stopped after script timeout" : "stop script timeout"
                );
            }

//            waitDrainResult(future);

            int exitCode = process.exitValue();
            boolean stopped = verifyGroupStopped(groupName, commonUtil);
            if (stopped) {
                reapManagedProcess(groupName, 10L);
                return new GaeactorStopResult(
                        true,
                        exitCode == 0 ? StopStatus.STOPPED : StopStatus.ALREADY_STOPPED,
                        exitCode,
                        outputFile.getAbsolutePath(),
                        "group stopped"
                );
            }

            return new GaeactorStopResult(false, StopStatus.STOP_FAILED, exitCode, outputFile.getAbsolutePath(), "group still alive");
        } catch (Exception e) {
            boolean stopped = verifyGroupStopped(groupName, commonUtil);
            if (stopped) {
                reapManagedProcess(groupName, 10L);
            }
            return new GaeactorStopResult(
                    stopped,
                    stopped ? StopStatus.ALREADY_STOPPED : StopStatus.STOP_FAILED,
                    -1,
                    outputFile.getAbsolutePath(),
                    e.getMessage()
            );
        } finally {
            destroyProcess(process);
        }
    }

    public void stopASimpleGaeactor(String groupName, String scriptDir, String workDir, String logDir, String shellCommand, String shellOption) {
        CommonUtil commonUtil = new CommonUtil();
        commonUtil.stopScript = scriptDir;
        commonUtil.workDir = workDir;
        commonUtil.gaeactorLogDir = logDir;
        commonUtil.shellCommand = shellCommand;
        commonUtil.shellOption = shellOption;
        commonUtil.pidDir = "/tmp/gaeactor-pids";
        commonUtil.stopTimeoutSeconds = 20L;
        stopSimpleGaeactor(groupName, commonUtil);
    }

    private String buildStartCommand(String groupName, Map<String, Integer> portMap, CommonUtil commonUtil) {
        StringBuilder commandBuilder = new StringBuilder(commonUtil.startScript);
        commandBuilder.append(" ").append(groupName);
        commandBuilder.append(" ").append(commonUtil.privateIp);
        commandBuilder.append(" ").append(portMap.get("gaeactor_hub_http_port"));
        commandBuilder.append(" ").append(portMap.get("gaeactor_hub_websocket_port"));
        commandBuilder.append(" ").append(portMap.get("gaeactor_hub_heartbeat_port"));
        commandBuilder.append(" ").append(portMap.get("review"));
        commandBuilder.append(" ").append(portMap.get("gaeactor_hub_manager_http_port"));
        commandBuilder.append(" ").append(portMap.get("gaeactor_hub_manager_websocket_port"));
        commandBuilder.append(" ").append(portMap.get("gaeactor_process_monitor_http_port"));
        commandBuilder.append(" ").append(commonUtil.privateIp);
        commandBuilder.append(" ").append(portMap.get("redis_port"));
        commandBuilder.append(" ").append(commonUtil.redisPwd);
        return commandBuilder.toString();
    }



    private Future<Void> drainProcessOutput(Process process, File outputFile) {
        return EXECUTOR_SERVICE.submit(() -> {
            try (BufferedReader outputReader = new BufferedReader(new InputStreamReader(process.getInputStream(), StandardCharsets.UTF_8));
                 BufferedWriter writer = new BufferedWriter(new FileWriter(outputFile, true))) {
                writeStream(outputReader, writer, "output");
            }
            return null;
        });
    }

    private void writeStream(BufferedReader reader, BufferedWriter writer, String header) throws Exception {
        writer.write(header);
        writer.newLine();
        writer.flush();
        String line;
        while ((line = reader.readLine()) != null) {
            writer.write(line);
            writer.newLine();
            writer.flush();
        }
    }

    private boolean waitProcessExit(Process process, long timeoutSeconds) throws InterruptedException {
        return process != null && process.waitFor(timeoutSeconds, TimeUnit.SECONDS);
    }

    private void waitDrainResult(Future<Void> future) throws Exception {
        if (future == null) {
            return;
        }
        future.get(OUTPUT_DRAIN_TIMEOUT_SECONDS, TimeUnit.SECONDS);
    }

    private boolean verifyGroupStopped(String groupName, CommonUtil commonUtil) {
        boolean alive = isGroupAlive(groupName, commonUtil);
        if (!alive) {
            cleanupPidFiles(groupName, commonUtil);
        }
        return !alive;
    }

    private boolean isGroupAlive(String groupName, CommonUtil commonUtil) {
        Path pgidFile = Paths.get(buildPgidFilePath(groupName, commonUtil));
        if (Files.exists(pgidFile)) {
            String pgid = readTrimmedFile(pgidFile);
            if (!pgid.isEmpty() && isPgidAlive(pgid, commonUtil)) {
                return true;
            }
        }

        Path pidFile = Paths.get(buildPidFilePath(groupName, commonUtil));
        if (Files.exists(pidFile)) {
            String pid = readTrimmedFile(pidFile);
            if (!pid.isEmpty() && isPidAlive(pid, commonUtil)) {
                return true;
            }
        }

        return isGroupProcessAlive(groupName);
    }

    private boolean isGroupProcessAlive(String groupName) {
        if (groupName == null || groupName.trim().isEmpty()) {
            return false;
        }

        long currentPid = ProcessHandle.current().pid();
        try (Stream<ProcessHandle> processes = ProcessHandle.allProcesses()) {
            return processes
                    .filter(process -> process.pid() != currentPid)
                    .anyMatch(process -> isRuntimeProcessForGroup(process.info(), groupName));
        } catch (Exception ignored) {
            return false;
        }
    }

    private boolean isRuntimeProcessForGroup(ProcessHandle.Info processInfo, String groupName) {
        String commandLine = processInfo.commandLine().orElse("");
        String command = processInfo.command().orElse("");
        boolean runtimeProcess = Arrays.stream(RUNTIME_PROCESS_MARKERS)
                .anyMatch(marker -> command.contains(marker) || commandLine.contains(marker));
        if (!runtimeProcess) {
            return false;
        }

        String[] arguments = processInfo.arguments().orElseGet(() -> new String[0]);
        if (Arrays.stream(arguments).anyMatch(groupName::equals)) {
            return true;
        }

        return Arrays.stream(commandLine.trim().split("\\s+"))
                .anyMatch(groupName::equals);
    }

    private boolean isPgidAlive(String pgid, CommonUtil commonUtil) {
        return runProbe("kill -0 -- -" + pgid, commonUtil);
    }

    private boolean isPidAlive(String pid, CommonUtil commonUtil) {
        return runProbe("kill -0 " + pid, commonUtil);
    }

    private boolean runProbe(String command, CommonUtil commonUtil) {
        Process process = null;
        try {
            ProcessBuilder processBuilder = new ProcessBuilder(commonUtil.shellCommand, commonUtil.shellOption, command);
            processBuilder.directory(new File(commonUtil.workDir));
            process = processBuilder.start();
            if (!waitProcessExit(process, 5L)) {
                return false;
            }
            return process.exitValue() == 0;
        } catch (Exception e) {
            return false;
        } finally {
            destroyProcess(process);
        }
    }

    private String readTrimmedFile(Path path) {
        try {
            return Files.readString(path, StandardCharsets.UTF_8).trim();
        } catch (Exception e) {
            return "";
        }
    }

    private String buildPidFilePath(String groupName, CommonUtil commonUtil) {
        return Paths.get(commonUtil.pidDir, groupName + ".pid").toString();
    }

    private String buildPgidFilePath(String groupName, CommonUtil commonUtil) {
        return Paths.get(commonUtil.pidDir, groupName + ".pgid").toString();
    }

    private void cleanupPidFiles(String groupName, CommonUtil commonUtil) {
        try {
            Files.deleteIfExists(Paths.get(buildPidFilePath(groupName, commonUtil)));
            Files.deleteIfExists(Paths.get(buildPgidFilePath(groupName, commonUtil)));
        } catch (Exception ignored) {
        }
    }

    private File createLogFile(String logDir, String groupName, String action) {
        try {
            String fileName = TimeUtil.getCurrentTime("yyyy-MM-dd HHmmss") + "_" + groupName + "_" + action + ".log";
            File outputFile = new File(logDir, fileName);
            File parent = outputFile.getParentFile();
            if (parent != null) {
                parent.mkdirs();
            }
            if (!outputFile.exists()) {
                outputFile.createNewFile();
            }
            return outputFile;
        } catch (Exception e) {
            throw new RuntimeException(e);
        }
    }

    private void reapManagedProcess(String groupName, long timeoutSeconds) {
        Process process = processMap.remove(groupName);
        Future<Void> future = logFutureMap.remove(groupName);
        if (process == null) {
            return;
        }

        try {
            if (process.isAlive()) {
                process.waitFor(timeoutSeconds, TimeUnit.SECONDS);
            }
            if (process.isAlive()) {
                process.destroy();
                if (!process.waitFor(2L, TimeUnit.SECONDS)) {
                    process.destroyForcibly();
                    process.waitFor(2L, TimeUnit.SECONDS);
                }
            }
            waitDrainResult(future);
        } catch (Exception e) {
            destroyProcess(process);
        }
    }

    private void destroyProcess(Process process) {
        if (process == null) {
            return;
        }
        try {
            if (process.isAlive()) {
                process.destroy();
                if (!process.waitFor(2L, TimeUnit.SECONDS)) {
                    process.destroyForcibly();
                    process.waitFor(2L, TimeUnit.SECONDS);
                }
            }
        } catch (Exception ignored) {
            if (process.isAlive()) {
                process.destroyForcibly();
            }
        }
    }
}
