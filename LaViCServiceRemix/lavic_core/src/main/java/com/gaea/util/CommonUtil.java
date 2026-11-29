package com.gaea.util;

import com.gaea.agentpattern.pojo.AgentRunningPattern;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.stereotype.Component;

import javax.annotation.PostConstruct;
import java.util.Arrays;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.stream.Collectors;

/**
 * Gaeactor 配置类
 */
@Component
public class CommonUtil {

    /**
     * 获取插件列表地址
     */
    @Value("${Gaeactor.getPlugins}")
    public String getPlugins;

    /**
     * 是否启用 GitLab
     */
    @Value("${gitlab.enable}")
    public Boolean gitLabEnable;

    /**
     * 是否启用 schema 校验
     */
    @Value("${schema.enableCheck}")
    public Boolean enableCheck;

    /**
     * DLL 文件目录
     */
    @Value("${dllPath}")
    public String ddlPath;

    @Value("${Gaeactor.ports}")
    private String portsString;

    @Value("${Gaeactor.sourcePorts}")
    private String sourcePortsString;

    public List<Integer> ports;

    public List<Integer> sourcePorts;

    /**
     * gaeactor 服务名列表
     */
    public List<String> serviceName;

    @Value("${Gaeactor.logDir}")
    public String gaeactorLogDir;

    @PostConstruct
    public void init() {
        ports = Arrays.stream(portsString.split(","))
                .map(Integer::parseInt)
                .collect(Collectors.toList());

        sourcePorts = Arrays.stream(sourcePortsString.split(","))
                .map(Integer::parseInt)
                .collect(Collectors.toList());

        serviceName = Arrays.stream(service.split(","))
                .collect(Collectors.toList());
    }

    /**
     * gaeactor 工作目录
     */
    @Value("${Gaeactor.workDir}")
    public String workDir;

    /**
     * 容器内网 IP
     */
    @Value("${Gaeactor.privateIp}")
    public String privateIp;

    /**
     * 对外访问 IP
     */
    @Value("${Gaeactor.publicIp}")
    public String publicIp;

    /**
     * Redis 密码
     */
    @Value("${Gaeactor.redisPwd}")
    public String redisPwd;

    /**
     * 需要分配端口的服务列表
     */
    @Value("${Gaeactor.service}")
    public String service;

    @Value("${Gaeactor.reviewUrl}")
    public String reviewUrl;

    /**
     * Shell 命令
     */
    @Value("${Gaeactor.shellCommand}")
    public String shellCommand;

    /**
     * Shell 参数
     */
    @Value("${Gaeactor.shellOption}")
    public String shellOption;

    /**
     * 启动脚本
     */
    @Value("${Gaeactor.startScript}")
    public String startScript;

    /**
     * 旧停止脚本，兼容保留
     */
    @Value("${Gaeactor.killScript}")
    public String killScript;

    /**
     * 新停止脚本
     */
    @Value("${Gaeactor.stopScript:${Gaeactor.killScript}}")
    public String stopScript;

    /**
     * pid/pgid 文件目录
     */
    @Value("${Gaeactor.pidDir:/tmp/gaeactor-pids}")
    public String pidDir;

    /**
     * 优雅停止等待时间
     */
    @Value("${Gaeactor.gracefulStopSeconds:10}")
    public long gracefulStopSeconds;

    /**
     * stop 脚本超时时间
     */
    @Value("${Gaeactor.stopTimeoutSeconds:20}")
    public long stopTimeoutSeconds;

    /**
     * gaeactor 镜像名
     */
    @Value("${Gaeactor.imageName}")
    public String imageName;

    @Value("${Gaeactor.maxPort}")
    public int maxPort = 30000;

    /**
     * 临时运行样式缓存
     */
    public static Map<String, AgentRunningPattern> tempRunPattern = new HashMap<>();
}
