package com.gaea.util;


import com.gaea.check.pojo.SharedMemoryInfo;
import com.github.dockerjava.api.DockerClient;
import com.github.dockerjava.api.async.ResultCallback;
import com.github.dockerjava.api.command.BuildImageCmd;
import com.github.dockerjava.api.command.BuildImageResultCallback;
import com.github.dockerjava.api.command.ExecCreateCmdResponse;
import com.github.dockerjava.api.command.LogContainerCmd;
import com.github.dockerjava.api.exception.NotFoundException;
import com.github.dockerjava.api.model.*;
import com.github.dockerjava.api.model.Container;
import com.github.dockerjava.api.model.Frame;
import com.github.dockerjava.api.model.Image;
import com.github.dockerjava.core.DockerClientBuilder;
import com.github.dockerjava.jaxrs.JerseyDockerHttpClient;
import lombok.Data;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.stereotype.Component;

import javax.annotation.PostConstruct;
import java.io.*;
import java.net.URI;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Date;
import java.util.List;
import java.util.concurrent.CompletableFuture;
import java.util.concurrent.ExecutionException;
import java.util.concurrent.TimeUnit;
import java.util.stream.Collectors;

/**
 * # 开放docker的对外服务端口
 * vim /lib/systemd/system/docker.service
 * ExecStart=/usr/bin/dockerd -H tcp://0.0.0.0:2375 -H unix://var/run/docker.sock
 * systemctl daemon-reload
 * systemctl restart docker
 */
@Component
@Data
public class DockerClientUtils {
    @Value("${docker.url}")
    private String dockerInstance = "tcp://127.0.0.1:2375";

    @Value("${docker.service}")
    private String sourceService = "";

    @Value("${docker.noDoEService}")
    private String noDoESourceService = "";

    private List<String> service = new ArrayList<>();
    private List<String> noDoEService = new ArrayList<>();


    /**
     * Init.
     */
    @PostConstruct
    public void init() {
        service = Arrays.stream(sourceService.split(","))
                .collect(Collectors.toList());
        noDoEService = Arrays.stream(noDoESourceService.split(","))
                .collect(Collectors.toList());
    }


    /**
     * 连接Docker服务器
     *
     * @return docker client
     */
    public DockerClient connectDocker() {
        URI uri = URI.create(dockerInstance);

        DockerClient dockerClient = DockerClientBuilder
                .getInstance(dockerInstance)
                .withDockerHttpClient(new JerseyDockerHttpClient.Builder()
                        .dockerHost(uri)
                        .build())
                .build();
        dockerClient.infoCmd().exec();
        return dockerClient;
    }

    /**
     * 获取容器的日志并返回它们。
     *
     * @param client      Docker客户端
     * @param containerId 容器ID
     * @return 返回包含所有日志条目的列表 logs
     */
    public static List<String> getLogs(DockerClient client, String containerId) {
        List<String> KEYWORDS = List.of("error");
        final List<String> logEntries = new ArrayList<>(); // 用于存储日志条目的列表

        LogContainerCmd logCmd = client.logContainerCmd(containerId)
                .withStdOut(true) // 获取标准输出
                .withStdErr(true) // 获取标准错误
                .withTimestamps(true) // 显示时间戳
                .withFollowStream(false); // 不跟随日志流


        // 使用 CompletableFuture 等待日志获取完成
        CompletableFuture<Void> future = new CompletableFuture<>();

        // 创建回调对象
        ResultCallback<Frame> logCallback = new ResultCallback<Frame>() {
            @Override
            public void close() throws IOException {

            }

            @Override
            public void onStart(Closeable closeable) {

            }

            @Override
            public void onNext(Frame frame) {
                if (frame.getPayload() != null) {
                    try {
                        String logEntry = new String(frame.getPayload(), "UTF-8");
                        String today = new SimpleDateFormat("yyyy-MM-dd").format(new Date()); // 获取当前日期
                        logEntries.add(logEntry);
                    } catch (UnsupportedEncodingException e) {
                        e.printStackTrace();
                    }
                }
            }

            @Override
            public void onError(Throwable throwable) {
                throwable.printStackTrace();
                future.completeExceptionally(throwable);
            }

            @Override
            public void onComplete() {
                future.complete(null);
            }
        };

        logCmd.exec(logCallback);

        try {
            // 等待日志获取完成
            future.get();
        } catch (InterruptedException | ExecutionException e) {
            e.printStackTrace();
        }

//        Collections.reverse(logEntries);

        return logEntries; // 返回收集的日志条目
    }


    /**
     * 启动容器
     *
     * @param client      the client
     * @param containerId the container id
     */
    public void restartContainer(DockerClient client, String containerId) {
        try {
            client.restartContainerCmd("core").exec();
            System.out.println("restart 命令已发送");
        } catch (Exception e) {
            e.printStackTrace();          // 关键
        }
    }

    /**
     * 启动容器
     *
     * @param client      the client
     * @param containerId the container id
     */
    public void startContainer(DockerClient client, String containerId) {
        client.startContainerCmd(containerId).exec();
    }

    /**
     * 停止容器
     *
     * @param client      the client
     * @param containerId the container id
     */
    public void stopContainer(DockerClient client, String containerId) {
        client.stopContainerCmd(containerId).exec();
    }

    /**
     * 删除容器
     *
     * @param client      the client
     * @param containerId the container id
     */
    public void removeContainer(DockerClient client, String containerId) {
        client.removeContainerCmd(containerId).withForce(true).exec();
    }


    /**
     * 获取容器列表
     *
     * @param client the client
     * @return containers
     */
    public List<Container> getContainers(DockerClient client) {
        return client.listContainersCmd().withShowAll(true).exec();
    }


    /**
     * 获取镜像列表
     *
     * @param client the client
     * @return images
     */
    public List<Image> getImages(DockerClient client) {
        return client.listImagesCmd().withShowAll(true).exec();
    }

    /**
     * 通过dockerFile构建镜像
     *
     * @param dockerClient the docker client
     * @param dockerFile   the docker file
     * @return 镜像Ids string
     */
    public String buildImage(DockerClient dockerClient, File dockerFile) {
        Logger logger = LoggerFactory.getLogger(DockerClientUtils.class);
        BuildImageCmd buildImageCmd = dockerClient.buildImageCmd(dockerFile);
        BuildImageResultCallback buildImageResultCallback = new BuildImageResultCallback() {
            @Override
            public void onNext(BuildResponseItem item) {
                logger.info("{}", item);
                super.onNext(item);
            }
        };

        return buildImageCmd.exec(buildImageResultCallback).awaitImageId();
        //logger.info(imageId);
    }


    /**
     * 获取指定容器的共享内存使用情况
     *
     * @param client      Docker客户端
     * @param containerId 容器ID
     * @return 共享内存使用情况的字符串
     */
    public SharedMemoryInfo getSharedMemoryUsage(DockerClient client, String containerId) {
        SharedMemoryInfo sharedMemoryInfo = new SharedMemoryInfo();

        if (containerId == null || client == null) {
            System.err.println("Error: DockerClient and ContainerId cannot be null.");
            return null;
        }

        String[] command = {"df", "-h", "/dev/shm"};

        ExecCreateCmdResponse execCreateCmdResponse;
        try {
            execCreateCmdResponse = client.execCreateCmd(containerId)
                    .withCmd(command)
                    .withAttachStdout(true) // Capture standard output
                    .withAttachStderr(true) // Capture standard error
                    .exec();
        } catch (NotFoundException e) {
//            System.err.println("Error: Container not found: " + containerId);
            return null;
        } catch (Exception e) {
//            System.err.println("Error creating exec command for container " + containerId + ": " + e.getMessage());
            return null;
        }

        ByteArrayOutputStream stdout = new ByteArrayOutputStream();
        ByteArrayOutputStream stderr = new ByteArrayOutputStream();

        try {
            boolean completed = client.execStartCmd(execCreateCmdResponse.getId())
                    .exec(new ResultCallback.Adapter<Frame>() {
                        @Override
                        public void onNext(Frame item) {
                            try {
                                if (item != null) {
                                    if (StreamType.STDOUT.equals(item.getStreamType())) {
                                        stdout.write(item.getPayload());
                                    } else if (StreamType.STDERR.equals(item.getStreamType())) {
                                        stderr.write(item.getPayload());
                                    }
                                }
                            } catch (IOException e) {
                                System.err.println("Error writing frame payload: " + e.getMessage());
                            }
                        }
                    })
                    .awaitCompletion(10, TimeUnit.SECONDS); // Wait up to 10 seconds

            String outputString = stdout.toString(StandardCharsets.UTF_8).trim();
            String errorString = stderr.toString(StandardCharsets.UTF_8).trim();

            if (!completed) {
//                System.err.println("Warning: Command execution timed out for container " + containerId);
                return null;
            }

            // Check if there was anything on stderr
            if (!errorString.isEmpty()) {
//                System.err.println("Error executing command in container " + containerId + ":\n" + errorString);
            } else if (!outputString.isEmpty()) {
                // --- Parse and Print Output using printf ---
                String[] lines = outputString.split("\\r?\\n"); // Split into lines

                if (lines.length >= 2) { // Need at least header and data line
                    String dataLine = lines[1].trim(); // Second line should be the data
                    String[] parts = dataLine.split("\\s+"); // Split by one or more spaces

                    // Expected format: Filesystem Size Used Avail Use% Mounted on
                    if (parts.length >= 6) {

                        sharedMemoryInfo.setFilesystem(String.format("%s", parts[0]));
                        sharedMemoryInfo.setSize(String.format("%s", parts[1]));
                        sharedMemoryInfo.setUsed(String.format("%s", parts[2]));
                        sharedMemoryInfo.setAvailable(String.format("%s", parts[3]));
                        sharedMemoryInfo.setUsagePercent(String.format("%s", parts[4]));
                        sharedMemoryInfo.setMountedOn(String.format("%s", parts[5]));

                        return sharedMemoryInfo;
                    } else {
                        System.err.println("Error: Could not parse data line. Expected 6+ parts, got " + parts.length + ". Line: '" + dataLine + "'");
                    }
                } else {
                    System.err.println("Error: Could not parse output. Expected 2+ lines, got " + lines.length + ". Output: '" + outputString + "'");
                }
                // --- End Parsing and Printing ---
            } else {
                System.out.println("Command executed in container " + containerId + " but produced no output.");
            }

        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
            System.err.println("Error: Command execution interrupted for container " + containerId + ": " + e.getMessage());
        } catch (Exception e) {
            System.err.println("Error during command execution or waiting for container " + containerId + ": " + e.getMessage());
        } finally {
            try { stdout.close(); } catch (IOException e) { /* ignore */ }
            try { stderr.close(); } catch (IOException e) { /* ignore */ }
        }
        return null;
    }




    /**
     * The entry point of application.
     *
     * @param args the input arguments
     */
    public static void main(String[] args) {
        DockerClientUtils dockerClientUtils = new DockerClientUtils();
        //连接Docker服务器
        DockerClient client = dockerClientUtils.connectDocker();

        dockerClientUtils.getSharedMemoryUsage(client, "d96c35d02143eea48c5ed231a2c6c1da2e7384a57d7469547c92e2536bb84b8e");




//        List<String> doe = getLogs(client, "agent");
//
//        for (String doeItem : doe) {
//            System.out.println(doeItem);
//        }

        //创建容器
        //CreateContainerResponse container = dockerClientUtils.createContainers(client,"nginx","nginx");
        //启动容器
        //dockerClientUtils.startContainer(client,container.getId());
        //停止容器
        //dockerClientUtils.stopContainer(client,"nginx");
        //删除容器
//        dockerClientUtils.removeContainer(client, "nginx");
        //获取镜像
//        List<Image> images = dockerClientUtils.getImages(client);
//        for (Image image : images) {
//            String toString = Arrays.stream(image.getRepoTags()).collect(Collectors.toList()).toString();
//            System.out.println("imageRepoTags:" + toString + " ===> mageId:" + image.getId());
//        }

        //获取容器
//        List<Container> containers = dockerClientUtils.getContainers(client);
//        for (Container container : containers) {
////            System.out.println(container);
//            System.out.println("ID:" + container.getId() + ",name:" + Arrays.toString(container.getNames()) + "   " + container.getState());
//        }

    }

}
