package com.gaea.client;

import com.alibaba.fastjson.JSON;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.rlconfig.pojo.RlConfig;
import com.gaea.rlconfig.pojo.RlLogs;
import com.gaea.service.rlconfig.RlConfigService;
import lombok.extern.slf4j.Slf4j;
import org.java_websocket.client.WebSocketClient;
import org.java_websocket.handshake.ServerHandshake;
import org.jose4j.json.JsonUtil;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.stereotype.Component;
import org.springframework.web.socket.*;
import org.springframework.web.socket.handler.TextWebSocketHandler;

import java.io.IOException;
import java.net.URI;
import java.nio.ByteBuffer;
import java.util.*;
import java.util.concurrent.*;
import java.util.concurrent.atomic.AtomicInteger;

/**
 * RL 专用 WebSocket 处理�?
 * 前端路径�?rl/{recordId}
 * 后台固定连接：ws://rl-serve:9000/rl  （通过 rl.ws-url 配置�?
 */
@Slf4j
@Component
public class RlServerHandler extends TextWebSocketHandler {
    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private RlConfigService rlConfigService;

    /* ====================== 常量/配置 ====================== */
    private final ObjectMapper objectMapper = new ObjectMapper();

    /** 线程池：共用即可，也可单独建 */
    private static final ScheduledThreadPoolExecutor RECONNECT_POOL =
            new ScheduledThreadPoolExecutor(4, r -> new Thread(r, "rl-ws-reconnect"));

    @Value("${rl.wsUrl}")
    private String rlBackendUrl;

    /* ====================== 会话/客户端池 ====================== */
    private final Map<String, Set<WebSocketSession>> frontendSessions = new ConcurrentHashMap<>();
    private final Map<String, DataSourceClient> dataSourceClients = new ConcurrentHashMap<>();

    /* ====================== 入口 ====================== */
    @Override
    public void afterConnectionEstablished(WebSocketSession session) throws Exception {
        String rlConfigSig = extractRecordId(session);
        if (rlConfigSig == null || rlConfigSig.isBlank()) {
            session.close(CloseStatus.POLICY_VIOLATION.withReason("缺少 配置Id"));
            return;
        }
        String url = rlBackendUrl+"/"+rlConfigSig;

        System.out.println(url);

        log.info("🟢 RL 前端连接: {}", rlConfigSig);
        frontendSessions.computeIfAbsent(rlConfigSig, k -> ConcurrentHashMap.newKeySet()).add(session);

        // 复用或新建后台客户端
        DataSourceClient client = dataSourceClients.get(rlConfigSig);
        if (client == null || client.isClosed()) {
            synchronized (dataSourceClients) {
                client = dataSourceClients.get(rlConfigSig);
                if (client == null || client.isClosed()) {
                    client = new DataSourceClient(rlConfigSig, URI.create(url));
                    if (client.connectBlocking(10, TimeUnit.SECONDS)) {
                        dataSourceClients.put(rlConfigSig, client);
                        log.info("�?RL 数据源客户端创建成功: {}", rlConfigSig);
                    } else {
                        log.error("�?RL 数据源连接超�? {}", rlConfigSig);
                        pushToFrontend(rlConfigSig, objectMapper.writeValueAsString(
                                Map.of("type", "error", "message", "连接 RL 后台超时")));
                        removeSession(rlConfigSig, session);
                    }
                }
            }
        }
    }

    @Override
    public void afterConnectionClosed(WebSocketSession session, CloseStatus status) {
        String rlConfigSig = extractRecordId(session);
        removeSession(rlConfigSig, session);
        // 5 秒后如果无前端会话，释放后台连接
        RECONNECT_POOL.schedule(() -> {
            if (!frontendSessions.containsKey(rlConfigSig)) {
                Optional.ofNullable(dataSourceClients.remove(rlConfigSig))
                        .ifPresent(client -> {
                            client.closePermanent();
                            log.info("🔌 RL 数据源已释放: {}", rlConfigSig);
                        });
            }
        }, 5, TimeUnit.SECONDS);
    }

    @Override
    public void handleTransportError(WebSocketSession session, Throwable ex) {
        String rlConfigSig = extractRecordId(session);
        removeSession(rlConfigSig, session);
    }

    /* ====================== 工具 ====================== */
    private String extractRecordId(WebSocketSession session) {
        String path = Objects.requireNonNull(session.getUri()).getPath();
        // 路径模板 /rl/{recordId}
        String[] parts = path.split("/", -1);
        return (parts.length >= 3 && !parts[2].isBlank()) ? parts[2] : null;
    }

    private void removeSession(String rlConfigSig, WebSocketSession session) {
        Set<WebSocketSession> set = frontendSessions.get(rlConfigSig);
        if (set != null) {
            set.remove(session);
            if (set.isEmpty()) frontendSessions.remove(rlConfigSig);
        }
    }

    private void closeAllConnections(String rlConfigSig) {
        Set<WebSocketSession> sessions = frontendSessions.remove(rlConfigSig);
        if (sessions != null) {
            sessions.forEach(s -> {
                try {
                    if (s.isOpen()) {
                        s.close(CloseStatus.NORMAL.withReason("training closed"));
                    }
                } catch (IOException ignore) {
                    // best-effort close
                }
            });
        }
        Optional.ofNullable(dataSourceClients.remove(rlConfigSig))
                .ifPresent(DataSourceClient::closePermanent);
    }

    /* 下行广播 */
    public void pushToFrontend(String rlConfigSig, String payload) {
        Set<WebSocketSession> sessions = frontendSessions.get(rlConfigSig);
        if (sessions == null || sessions.isEmpty()) return;
        sessions.forEach(s -> {
            if (s.isOpen()) {
                try { s.sendMessage(new TextMessage(payload)); }
                catch (IOException e) { removeSession(rlConfigSig, s); }
            } else { removeSession(rlConfigSig, s); }
        });
    }


    /* ====================== 内部类：后台客户�?====================== */
    public class DataSourceClient extends WebSocketClient {
        private final String rlConfigSig;
        private final AtomicInteger attempts = new AtomicInteger(0);

        DataSourceClient(String rlConfigSig, URI uri) {
            super(uri);
            this.rlConfigSig = rlConfigSig;
        }

        @Override
        public void onOpen(ServerHandshake handshake) {
            log.debug("RL 后台连接成功，等待shu?...");
        }


        @Override
        public void onMessage(String message) {
            try {

//                System.out.println(message);
                //将消息转换为java对象
                RlLogs logs = JSON.parseObject(message, RlLogs.class);

                //获取当前步长和时
                Long time = logs.getTime();
                int step = logs.getLoss().getStep();

                RlConfig config = mongoTemplate.findById(rlConfigSig, RlConfig.class);

                if(config==null){
                    rlConfigService.stopRlConfig(rlConfigSig);
                    logs.getLogs().add("强化学习配置不存在！！！已强制关闭训练！");
                    logs.setStop(true);
                    pushToFrontend(rlConfigSig,JSON.toJSONString(logs));
                    closeAllConnections(rlConfigSig);
                    return;
                }

                //获取超时时间
                Long timeout =100L;
                Long totalMaxStep =1000L;
                if(config.getTerminationCondition()!=null){
                    timeout = config.getTerminationCondition().getTimeout();
                    totalMaxStep = config.getTerminationCondition().getTotalMaxStep();
                }


                //训练已经超过最大步长或超时时间 训练关闭
                if(step>totalMaxStep || time>timeout){
                    rlConfigService.stopRlConfig(rlConfigSig);
                    logs.getLogs().add("训练已经超过最大步长或超时时间,训练关闭！！");
                    logs.setStop(true);
                    pushToFrontend(rlConfigSig,JSON.toJSONString(logs));
                    closeAllConnections(rlConfigSig);
                    return;
                }else {
                    pushToFrontend(rlConfigSig, message);
                }
            } catch (Exception e) {
                log.error("处理 RL 文本消息失败", e);
            }
        }

        @Override
        public void onClose(int code, String reason, boolean remote) {
            log.info("🔌 RL 后台连接关闭: code={}, reason={}, remote={}", code, reason, remote);
            if (remote) scheduleReconnect();
        }

        @Override
        public void onError(Exception ex) {
            dataSourceClients.remove(rlConfigSig);
            log.error("RL 后台错误: {}", rlConfigSig, ex);
        }

        /* 指数退避重连，5 次后放弃 */
        private void scheduleReconnect() {
            int count = attempts.incrementAndGet();
            if (count > 5) {
                log.warn("放弃 RL 重连: {}", rlConfigSig);
                return;
            }
            int delay = Math.min(1 << (count - 1), 60);
            RECONNECT_POOL.schedule(() -> {
                try {
                    if (!isOpen()) reconnectBlocking();
                } catch (Exception e) {
                    log.error("RL 重连异常: {}", rlConfigSig, e);
                }
            }, delay, TimeUnit.SECONDS);
        }

        void closePermanent() {
            try { closeBlocking(); } catch (InterruptedException ignore) { Thread.currentThread().interrupt(); }
        }
    }
}

