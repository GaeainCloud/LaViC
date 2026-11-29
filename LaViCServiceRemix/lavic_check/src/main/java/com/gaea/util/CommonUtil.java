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
 * Gaeactor配置类
 */
@Component
public class CommonUtil {

    @Value("${docker.monitor.ip}")
    public String monitorIp;


    @Value("${docker.monitor.username}")
    public String serverUsername;

    @Value("${docker.monitor.password}")
    public String serverPwd;








}
