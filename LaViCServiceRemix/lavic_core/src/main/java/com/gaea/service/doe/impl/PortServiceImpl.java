package com.gaea.service.doe.impl;

import com.gaea.doe.pojo.ContainerPort;
import com.gaea.doe.pojo.DoeInstanceConnect;
import com.gaea.doe.pojo.PortStatus;
import com.gaea.service.doe.PortService;
import com.gaea.util.CommonUtil;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Sort;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.aggregation.Aggregation;
import org.springframework.data.mongodb.core.aggregation.AggregationResults;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.data.mongodb.core.query.Update;
import org.springframework.stereotype.Service;

import java.net.ServerSocket;
import java.util.*;
import java.util.stream.Collectors;

@Service
public class PortServiceImpl implements PortService {
    private static final Logger LOGGER = LoggerFactory.getLogger(PortServiceImpl.class);

    @Autowired
    private MongoTemplate mongoTemplate;

    @Autowired
    private CommonUtil commonUtil;

    @Override
    public List<Integer> getFalsePort() {
        Query query = new Query(Criteria.where("status").is(false));
        List<PortStatus> portStatus = mongoTemplate.find(query, PortStatus.class);
        return portStatus.stream().map(PortStatus::getPort).collect(Collectors.toList());
    }

    @Override
    public List<Integer> getTruePort() {
        Query query = new Query(Criteria.where("status").is(true));
        List<PortStatus> portStatus = mongoTemplate.find(query, PortStatus.class);
        return portStatus.stream().map(PortStatus::getPort).collect(Collectors.toList());
    }

    @Override
    public int getMaxPort() {
        Aggregation aggregation = Aggregation.newAggregation(
                Aggregation.sort(Sort.Direction.DESC, "_id"),
                Aggregation.limit(1)
        );

        AggregationResults<PortStatus> result = mongoTemplate.aggregate(aggregation, "PortStatus", PortStatus.class);
        List<PortStatus> portStatusList = result.getMappedResults();
        if (!portStatusList.isEmpty()) {
            return portStatusList.get(0).getPort();
        } else {
            return 30000;
        }
    }

    @Override
    public void setPortTrue(int port) {
        Query query = new Query(Criteria.where("port").is(port));
        Update update = new Update();
        update.set("status", true);
        mongoTemplate.upsert(query, update, PortStatus.class);
    }

    @Override
    public void setPortFalse(List<DoeInstanceConnect> connects) {
        if (connects == null || connects.isEmpty()) {
            return;
        }

        List<Integer> ports = connects.stream()
                .filter(Objects::nonNull)
                .filter(connect -> connect.getPorts() != null)
                .flatMap(connect -> connect.getPorts().stream()
                        .map(ContainerPort::getHostPort)
                        .filter(Objects::nonNull))
                .distinct()
                .collect(Collectors.toList());

        for (Integer port : ports) {
            try {
                if (isPortOccupied(port)) {
                    System.out.println("port " + port + " is still occupied, fallback release starts");

                    if (System.getProperty("os.name").toLowerCase().contains("windows")) {
                        String command = "netstat -ano | findstr :" + port;
                        Process process = Runtime.getRuntime().exec(command);
                        java.io.BufferedReader reader = new java.io.BufferedReader(
                                new java.io.InputStreamReader(process.getInputStream()));

                        String line;
                        while ((line = reader.readLine()) != null) {
                            if (line.contains("LISTENING")) {
                                String[] parts = line.trim().split("\\s+");
                                String pid = parts[parts.length - 1];
                                Runtime.getRuntime().exec("taskkill /F /PID " + pid);
                            }
                        }
                        reader.close();
                    } else {
                        releasePortBySignal(port);
                    }
                }
            } catch (Exception e) {
                LOGGER.warn("release port failed, port={}", port, e);
            }
        }

        Query query = new Query(Criteria.where("port").in(ports));
        mongoTemplate.updateMulti(query, new Update().set("status", false), PortStatus.class);
        System.out.println("released ports " + ports);
    }

    @Override
    public void setMaxPort(int maxPort) {
        Query query1 = new Query(Criteria.where("max").is(true));
        Update update1 = new Update().set("max", false);
        mongoTemplate.updateMulti(query1, update1, "PortStatus");

        Query query2 = new Query(Criteria.where("port").is(maxPort));
        Update update2 = new Update().set("max", true);
        long count = mongoTemplate.count(query2, "PortStatus");

        if (count > 0) {
            mongoTemplate.updateFirst(query2, update2, "PortStatus");
        } else {
            throw new IllegalArgumentException("No document found for port: " + maxPort);
        }
    }

    @Override
    public void updateBatch(List<Integer> allPort) {
        Query query = new Query(Criteria.where("port").in(allPort));
        Update update = new Update();
        update.set("status", false);
        mongoTemplate.updateMulti(query, update, PortStatus.class);
    }

    @Override
    public void deletePort(List<Integer> allPort) {
        Query query = new Query(Criteria.where("port").in(allPort));
        mongoTemplate.remove(query, PortStatus.class);
    }

    @Override
    public void getGaeactorPort(List<ContainerPort> connectPorts, Map<String, Integer> portMap) {
        List<Integer> ports = getFalsePort();
        System.out.println("reusable ports: " + ports);

        Integer maxPort = getMaxPort();
        if (maxPort == null) {
            maxPort = commonUtil.maxPort;
        }
        System.out.println("current max port " + maxPort);

        Iterator<Integer> iterator = ports.iterator();
        int occupiedPorts = 0;
        while (iterator.hasNext()) {
            Integer next = iterator.next();
            if (isPortOccupied(next)) {
                iterator.remove();
                occupiedPorts++;
            }
        }
        System.out.println("available reusable ports: " + ports.size() + ", occupied reusable ports: " + occupiedPorts);

        List<String> serviceNames = commonUtil.serviceName;
        if (serviceNames.isEmpty()) {
            System.out.println("service names are empty");
            return;
        }

        int reusedPorts = 0;
        int newPorts = 0;
        List<Integer> availablePorts = new ArrayList<>(ports);

        for (String serviceName : serviceNames) {
            Integer nextPort = null;
            boolean portAssigned = false;
            int retryCount = 0;
            final int maxRetries = 3;

            while (!portAssigned && retryCount < maxRetries) {
                try {
                    if (!availablePorts.isEmpty()) {
                        nextPort = availablePorts.remove(0);
                        if (reservePort(nextPort)) {
                            setPortTrue(nextPort);
                            portAssigned = true;
                            reusedPorts++;
                        } else {
                            continue;
                        }
                    } else {
                        maxPort++;
                        nextPort = maxPort;
                        while (isPortOccupied(nextPort) || !reservePort(nextPort)) {
                            maxPort++;
                            nextPort = maxPort;
                            if (nextPort > 65535) {
                                throw new IllegalStateException("no available port");
                            }
                        }
                        savePort(nextPort);
                        portAssigned = true;
                        newPorts++;
                    }
                } catch (Exception e) {
                    retryCount++;
                    if (retryCount >= maxRetries) {
                        throw new IllegalStateException("failed to allocate port after retries", e);
                    }
                }
            }

            if (!portAssigned) {
                throw new IllegalStateException("failed to allocate port for " + serviceName);
            }

            ContainerPort containerPort = new ContainerPort();
            containerPort.setHostPort(nextPort);
            containerPort.setHostIP(commonUtil.publicIp);
            containerPort.setPrivateIP(commonUtil.privateIp);
            containerPort.setName(serviceName);
            connectPorts.add(containerPort);
            portMap.put(serviceName, nextPort);
        }

        System.out.println("port assignment completed. reused=" + reusedPorts + ", new=" + newPorts + ", map=" + portMap);
    }

    private boolean isPortOccupied(int port) {
        if (port <= 0 || port > 65535) {
            return true;
        }

        ServerSocket serverSocket = null;
        try {
            serverSocket = new ServerSocket(port);
            return false;
        } catch (Exception e) {
            return true;
        } finally {
            if (serverSocket != null) {
                try {
                    serverSocket.close();
                } catch (Exception ignored) {
                }
            }
        }
    }

    private boolean reservePort(int port) {
        if (port <= 0 || port > 65535) {
            return false;
        }

        ServerSocket serverSocket = null;
        try {
            serverSocket = new ServerSocket(port);
            serverSocket.setReuseAddress(true);
            return true;
        } catch (Exception e) {
            return false;
        } finally {
            if (serverSocket != null) {
                try {
                    serverSocket.close();
                } catch (Exception ignored) {
                }
            }
        }
    }

    private void releasePortBySignal(Integer port) throws Exception {
        // Only terminate the process that is actually listening on the runtime
        // port. A broad `lsof -i` also returns this Core process when it has an
        // outbound connection to the Hub and can therefore make Core kill itself.
        Process process = new ProcessBuilder(
                "lsof", "-nP", "-iTCP:" + port, "-sTCP:LISTEN", "-t"
        ).start();
        java.io.BufferedReader reader = new java.io.BufferedReader(
                new java.io.InputStreamReader(process.getInputStream()));

        String pid;
        while ((pid = reader.readLine()) != null) {
            if (isCurrentProcess(pid) || isCoreMainProcess(pid)) {
                LOGGER.warn("Skip fallback kill for core main process, pid={}, port={}", pid, port);
                continue;
            }

            LOGGER.warn("Fallback release for occupied port {}, pid={}", port, pid);
            Runtime.getRuntime().exec("kill -TERM " + pid);
            if (!waitPidExit(pid, 3L)) {
                Runtime.getRuntime().exec("kill -KILL " + pid);
                waitPidExit(pid, 2L);
            }
        }
        reader.close();
    }

    private boolean isCurrentProcess(String pid) {
        try {
            return Long.parseLong(pid.trim()) == ProcessHandle.current().pid();
        } catch (RuntimeException e) {
            return false;
        }
    }

    private boolean isCoreMainProcess(String pid) {
        try {
            Process process = Runtime.getRuntime().exec(new String[]{"bash", "-c", "ps -p " + pid + " -o args="});
            java.io.BufferedReader reader = new java.io.BufferedReader(
                    new java.io.InputStreamReader(process.getInputStream()));
            String line = reader.readLine();
            reader.close();
            return line != null && line.contains("core.jar");
        } catch (Exception e) {
            return false;
        }
    }

    private boolean waitPidExit(String pid, long timeoutSeconds) {
        long deadline = System.currentTimeMillis() + timeoutSeconds * 1000;
        while (System.currentTimeMillis() < deadline) {
            try {
                Process process = Runtime.getRuntime().exec(new String[]{"bash", "-c", "kill -0 " + pid});
                int exitCode = process.waitFor();
                if (exitCode != 0) {
                    return true;
                }
                Thread.sleep(200L);
            } catch (Exception e) {
                return true;
            }
        }
        return false;
    }

    @Override
    public void savePort(int port) {
        if (port > 0) {
            PortStatus portStatus = new PortStatus(port, true, false);
            mongoTemplate.save(portStatus);
        }
    }
}
