package com.gaea.util.doe;

import com.gaea.util.CommonUtil;
import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.UUID;
import java.util.concurrent.TimeUnit;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

class GaeactorCommandTest {

    @TempDir
    Path tempDir;

    private final List<Process> testProcesses = new ArrayList<>();

    @AfterEach
    void stopTestProcesses() throws InterruptedException {
        for (Process process : testProcesses) {
            if (process.isAlive()) {
                process.destroyForcibly();
            }
            process.waitFor(3, TimeUnit.SECONDS);
        }
    }

    @Test
    void stopsRuntimeProcessWhenPidFilesAreMissing() throws Exception {
        String groupName = uniqueGroupName();
        Process runtimeProcess = startRuntimeProcess(groupName);
        Path stopScript = writeScript(
                "stop-runtime.sh",
                "#!/bin/bash\nkill -KILL " + runtimeProcess.pid() + "\n"
        );

        GaeactorCommand.GaeactorStopResult result = new GaeactorCommand()
                .stopSimpleGaeactor(groupName, commonUtil(stopScript));

        assertTrue(result.isSuccess());
        assertEquals(GaeactorCommand.StopStatus.STOPPED, result.getStatus());
        assertTrue(runtimeProcess.waitFor(3, TimeUnit.SECONDS));
        assertFalse(runtimeProcess.isAlive());
    }

    @Test
    void reportsFailureWhenStopScriptLeavesRuntimeProcessAlive() throws Exception {
        String groupName = uniqueGroupName();
        Process runtimeProcess = startRuntimeProcess(groupName);
        Path stopScript = writeScript("leave-runtime-running.sh", "#!/bin/bash\nexit 0\n");

        GaeactorCommand.GaeactorStopResult result = new GaeactorCommand()
                .stopSimpleGaeactor(groupName, commonUtil(stopScript));

        assertFalse(result.isSuccess());
        assertEquals(GaeactorCommand.StopStatus.STOP_FAILED, result.getStatus());
        assertTrue(runtimeProcess.isAlive());
    }

    @Test
    void reportsAlreadyStoppedWhenNoRuntimeProcessOrPidFileExists() throws Exception {
        Path stopScript = writeScript("unused-stop.sh", "#!/bin/bash\nexit 99\n");

        GaeactorCommand.GaeactorStopResult result = new GaeactorCommand()
                .stopSimpleGaeactor(uniqueGroupName(), commonUtil(stopScript));

        assertTrue(result.isSuccess());
        assertEquals(GaeactorCommand.StopStatus.ALREADY_STOPPED, result.getStatus());
    }

    @Test
    void drainsStderrWithoutBlockingLongRunningRuntimeStartup() throws Exception {
        String groupName = uniqueGroupName();
        Path startScript = writeScript(
                "run_group_cmd.sh",
                "#!/bin/bash\n" +
                        "yes stderr-flood | head -c 262144 >&2\n" +
                        "echo stderr-drained\n"
        );
        Path stopScript = writeScript("unused-stop.sh", "#!/bin/bash\nexit 0\n");
        CommonUtil commonUtil = commonUtil(stopScript);
        commonUtil.startScript = startScript.toString();
        commonUtil.privateIp = "127.0.0.1";
        commonUtil.redisPwd = "test";

        GaeactorCommand.GaeactorStartResult result = new GaeactorCommand()
                .startSimpleGaeactor(groupName, testPorts(), commonUtil);

        assertTrue(result.isSuccess());
        Path logPath = Path.of(result.getLogPath());
        assertTrue(waitForLogText(logPath, "stderr-drained", 5, TimeUnit.SECONDS));
    }

    private Process startRuntimeProcess(String groupName) throws IOException {
        Path runtimeScript = writeScript(
                "gaeactor-hub-" + groupName,
                "#!/bin/bash\nwhile true; do /bin/sleep 1; done\n"
        );
        Process process = new ProcessBuilder(runtimeScript.toString(), groupName).start();
        testProcesses.add(process);
        assertTrue(process.isAlive());
        return process;
    }

    private Path writeScript(String fileName, String content) throws IOException {
        Path script = tempDir.resolve(fileName);
        Files.writeString(script, content, StandardCharsets.UTF_8);
        assertTrue(script.toFile().setExecutable(true));
        return script;
    }

    private CommonUtil commonUtil(Path stopScript) throws IOException {
        Path logsDir = Files.createDirectories(tempDir.resolve("logs"));
        Path pidDir = Files.createDirectories(tempDir.resolve("pids"));

        CommonUtil commonUtil = new CommonUtil();
        commonUtil.stopScript = stopScript.toString();
        commonUtil.workDir = tempDir.toString();
        commonUtil.gaeactorLogDir = logsDir.toString();
        commonUtil.shellCommand = "/bin/bash";
        commonUtil.shellOption = "-c";
        commonUtil.pidDir = pidDir.toString();
        commonUtil.stopTimeoutSeconds = 3L;
        return commonUtil;
    }

    private Map<String, Integer> testPorts() {
        return Map.of(
                "gaeactor_hub_http_port", 30001,
                "gaeactor_hub_websocket_port", 30002,
                "gaeactor_hub_heartbeat_port", 30003,
                "review", 30004,
                "gaeactor_hub_manager_http_port", 30005,
                "gaeactor_hub_manager_websocket_port", 30006,
                "gaeactor_process_monitor_http_port", 30007,
                "redis_port", 30008
        );
    }

    private boolean waitForLogText(Path path, String expected, long timeout, TimeUnit unit) throws Exception {
        long deadline = System.nanoTime() + unit.toNanos(timeout);
        while (System.nanoTime() < deadline) {
            if (Files.exists(path) && Files.readString(path).contains(expected)) {
                return true;
            }
            Thread.sleep(25L);
        }
        return false;
    }

    private String uniqueGroupName() {
        return "sr_test_" + UUID.randomUUID().toString().replace("-", "");
    }
}
