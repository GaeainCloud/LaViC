package com.gaea.client;

import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.cmo.pojo.SimulationStatus;
import com.gaea.doe.pojo.ContainerPort;
import com.gaea.doe.pojo.DoeInstanceConnect;
import lombok.extern.slf4j.Slf4j;
import org.java_websocket.client.WebSocketClient;
import org.java_websocket.handshake.ServerHandshake;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.stereotype.Component;
import org.springframework.web.socket.BinaryMessage;
import org.springframework.web.socket.CloseStatus;
import org.springframework.web.socket.TextMessage;
import org.springframework.web.socket.WebSocketSession;
import org.springframework.web.socket.handler.TextWebSocketHandler;

import java.net.URI;
import java.net.ConnectException;
import java.nio.ByteBuffer;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.Objects;
import java.util.Set;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.ScheduledThreadPoolExecutor;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicInteger;

@Slf4j
@Component
public class WebSocketServerHandler extends TextWebSocketHandler {

    @Autowired
    private MongoTemplate mongoTemplate;

    private final ObjectMapper objectMapper = new ObjectMapper();

    // recordId_portName -> frontend sessions
    private final Map<String, Set<WebSocketSession>> frontendSessions = new ConcurrentHashMap<>();
    // recordId_portName -> datasource websocket client
    private final Map<String, DataSourceClient> dataSourceClients = new ConcurrentHashMap<>();

    private static final ScheduledThreadPoolExecutor RECONNECT_POOL =
            new ScheduledThreadPoolExecutor(10, r -> new Thread(r, "ws-reconnect"));

    /**
     * The gaeactor binary stream continuously sends application data, but its
     * websocket implementation does not answer the protocol-level ping frames
     * emitted by Java-WebSocket's connection-lost checker. Leaving the library
     * default enabled therefore tears down a healthy stream after about two
     * minutes and leaves the frontend connected to a session with no new data.
     * TCP close/error handling remains active when this ping-only checker is off.
     */
    private static final int DATASOURCE_CONNECTION_LOST_TIMEOUT_SECONDS = 0;

    private static final Map<String, String> NAME_TO_PORT;

    static {
        Map<String, String> m = new HashMap<>();
        m.put("connect", "gaeactor_hub_websocket_port");
        m.put("review", "review");
        m.put("log", "gaeactor_hub_manager_websocket_port");
        NAME_TO_PORT = Map.copyOf(m);
    }

    @Override
    public void afterConnectionEstablished(WebSocketSession session) throws Exception {
        String recordId = extractRecordId(session);
        String portName = extractPortName(session);

        if (recordId == null) {
            session.close(CloseStatus.POLICY_VIOLATION.withReason("missing recordId"));
            return;
        }
        if (portName == null || !NAME_TO_PORT.containsKey(portName)) {
            session.close(CloseStatus.POLICY_VIOLATION.withReason("unsupported websocket channel"));
            return;
        }

        DoeInstanceConnect connect = mongoTemplate.findById(recordId, DoeInstanceConnect.class);
        if (connect == null) {
            // stopped record or stale frontend reconnect
            session.close(CloseStatus.POLICY_VIOLATION.withReason("record not running"));
            return;
        }
        if (!isConnectActive(connect)) {
            session.close(CloseStatus.POLICY_VIOLATION.withReason("record stopping or stopped"));
            return;
        }

        ContainerPort target = findPort(connect.getPorts(), portName);
        if (target == null || target.getPrivateIP() == null || target.getHostPort() == null) {
            session.close(CloseStatus.POLICY_VIOLATION.withReason("record has no target port"));
            return;
        }

        String key = buildKey(recordId, portName);
        frontendSessions.computeIfAbsent(key, k -> ConcurrentHashMap.newKeySet()).add(session);
        log.info("Frontend connect: {} {}", recordId, portName);

        String externalUrl = new URI("ws", null, target.getPrivateIP(), target.getHostPort(), "/", null, null).toString();
        DataSourceClient client = dataSourceClients.get(key);
        if (client != null && !client.isClosed()) {
            return;
        }

        synchronized (dataSourceClients) {
            client = dataSourceClients.get(key);
            if (client == null || client.isClosed()) {
                client = new DataSourceClient(recordId, key, URI.create(externalUrl));
                if (client.connectBlocking(10, TimeUnit.SECONDS)) {
                    dataSourceClients.put(key, client);
                    log.info("Data source client ready: {}", key);
                } else {
                    dataSourceClients.remove(key, client);
                    log.error("Data source connect timeout: {}", key);
                    pushToFrontend(key, objectMapper.writeValueAsString(
                            Map.of("type", "error", "message", "upstream connect timeout")));
                    safeCloseSession(session, CloseStatus.SERVER_ERROR.withReason("upstream connect timeout"));
                    removeSession(key, session);
                }
            }
        }
    }

    @Override
    public void afterConnectionClosed(WebSocketSession session, CloseStatus status) {
        String key = buildKey(session);
        removeSession(key, session);
        RECONNECT_POOL.schedule(() -> {
            if (!frontendSessions.containsKey(key)) {
                DataSourceClient client = dataSourceClients.remove(key);
                if (client != null) {
                    client.closePermanent();
                    log.info("Release data source client: {}", key);
                }
            }
        }, 5, TimeUnit.SECONDS);
    }

    @Override
    public void handleTransportError(WebSocketSession session, Throwable ex) {
        String key = buildKey(session);
        removeSession(key, session);
        safeCloseSession(session, CloseStatus.SERVER_ERROR.withReason("transport error"));
    }

    private String extractRecordId(WebSocketSession session) {
        String path = Objects.requireNonNull(session.getUri()).getPath();
        String[] parts = path.split("/", -1);
        return (parts.length >= 3 && !parts[2].isBlank()) ? parts[2] : null;
    }

    private String extractPortName(WebSocketSession session) {
        String path = Objects.requireNonNull(session.getUri()).getPath();
        String[] parts = path.split("/", -1);
        return (parts.length >= 3 && !parts[1].isBlank()) ? parts[1] : null;
    }

    private String buildKey(String recordId, String portName) {
        return recordId + "_" + portName;
    }

    private String buildKey(WebSocketSession session) {
        return buildKey(extractRecordId(session), extractPortName(session));
    }

    private void removeSession(String key, WebSocketSession session) {
        Set<WebSocketSession> set = frontendSessions.get(key);
        if (set != null) {
            set.remove(session);
            if (set.isEmpty()) {
                frontendSessions.remove(key);
            }
        }
    }

    private ContainerPort findPort(List<ContainerPort> ports, String name) {
        if (ports == null || name == null) {
            return null;
        }
        String mapped = NAME_TO_PORT.get(name);
        if (mapped == null) {
            return null;
        }
        return ports.stream()
                .filter(Objects::nonNull)
                .filter(p -> mapped.equals(p.getName()))
                .findFirst()
                .orElse(null);
    }

    private void safeCloseSession(WebSocketSession session, CloseStatus status) {
        try {
            if (session != null && session.isOpen()) {
                session.close(status);
            }
        } catch (Exception ignore) {
        }
    }

    private void closeFrontendSessions(String key, CloseStatus status) {
        Set<WebSocketSession> sessions = frontendSessions.remove(key);
        if (sessions == null || sessions.isEmpty()) {
            return;
        }
        for (WebSocketSession session : sessions) {
            safeCloseSession(session, status);
        }
    }

    private boolean isConnectActive(DoeInstanceConnect connect) {
        if (connect == null) {
            return false;
        }
        String status = connect.getStatus();
        return SimulationStatus.RUNNING.equals(status)
                || SimulationStatus.PAUSED.equals(status)
                || SimulationStatus.PART_RUNNING.equals(status);
    }

    private boolean isUpstreamUnavailable(Exception ex) {
        if (ex == null) {
            return false;
        }
        if (ex instanceof ConnectException) {
            return true;
        }
        String message = ex.getMessage();
        if (message == null) {
            return false;
        }
        String normalized = message.toLowerCase();
        return normalized.contains("connection refused")
                || normalized.contains("connectexception");
    }

    public void pushToFrontend(String key, String payload) {
        Set<WebSocketSession> sessions = frontendSessions.get(key);
        if (sessions == null || sessions.isEmpty()) {
            return;
        }
        for (WebSocketSession session : sessions) {
            if (!session.isOpen()) {
                removeSession(key, session);
                continue;
            }
            try {
                session.sendMessage(new TextMessage(payload));
            } catch (Exception e) {
                if (isSessionClosedException(e)) {
                    System.out.println("Skip text push because frontend session is closed. key=" + key);
                }
                removeSession(key, session);
            }
        }
    }

    public void pushBinaryToFrontend(String key, byte[] binaryData) {
        Set<WebSocketSession> sessions = frontendSessions.get(key);
        if (sessions == null || sessions.isEmpty()) {
            return;
        }
        for (WebSocketSession session : sessions) {
            if (!session.isOpen()) {
                removeSession(key, session);
                continue;
            }
            try {
                session.sendMessage(new BinaryMessage(ByteBuffer.wrap(binaryData)));
            } catch (Exception e) {
                if (isSessionClosedException(e)) {
                    System.out.println("Skip binary push because frontend session is closed. key=" + key);
                }
                removeSession(key, session);
            }
        }
    }

    private boolean isSessionClosedException(Throwable ex) {
        String message = ex == null ? null : ex.getMessage();
        if (message == null) {
            return false;
        }
        String normalized = message.toLowerCase();
        return normalized.contains("session has been closed")
                || normalized.contains("message will not be sent because the websocket session has been closed");
    }

    public class DataSourceClient extends WebSocketClient {
        private final String recordId;
        private final String key;
        private final AtomicInteger attempts = new AtomicInteger(0);

        DataSourceClient(String recordId, String key, URI uri) {
            super(uri);
            this.recordId = recordId;
            this.key = key;
            setConnectionLostTimeout(DATASOURCE_CONNECTION_LOST_TIMEOUT_SECONDS);
        }

        @Override
        public void onOpen(ServerHandshake handshake) {
            attempts.set(0);
            sendSubscribeMessage();
        }

        private void sendSubscribeMessage() {
            String[] messages = {
                    recordId,
                    "{\"recordId\":\"" + recordId + "\"}",
                    "{\"action\":\"subscribe\",\"recordId\":\"" + recordId + "\"}"
            };
            try {
                for (String msg : messages) {
                    send(msg);
                    Thread.sleep(500);
                }
            } catch (Exception e) {
                log.error("Send subscribe message failed: {}", recordId, e);
                close();
            }
        }

        @Override
        public void onMessage(String message) {
            try {
                String json = objectMapper.writeValueAsString(Map.of(
                        "type", "text",
                        "recordId", recordId,
                        "data", message,
                        "timestamp", System.currentTimeMillis()
                ));
                pushToFrontend(key, json);
            } catch (Exception e) {
                log.error("Handle text message failed: {}", recordId, e);
            }
        }

        @Override
        public void onMessage(ByteBuffer bytes) {
            byte[] data = new byte[bytes.remaining()];
            bytes.get(data);
            pushBinaryToFrontend(key, data);
        }

        @Override
        public void onClose(int code, String reason, boolean remote) {
            log.info("Data source closed: code={}, reason={}, remote={}, record={}", code, reason, remote, recordId);
            if (remote) {
                scheduleReconnect();
            }
        }

        @Override
        public void onError(Exception ex) {
            if (isSessionClosedException(ex)) {
                System.out.println("Frontend websocket already closed, ignore datasource push error. record=" + recordId);
                return;
            }
            if (!frontendSessions.containsKey(key)) {
                System.out.println("No frontend session for record, ignore datasource error. record=" + recordId);
                return;
            }
            if (isUpstreamUnavailable(ex)) {
                dataSourceClients.remove(key, this);
                log.warn("Data source unavailable, close frontend sessions: {}", recordId);
                closeFrontendSessions(key, CloseStatus.NORMAL.withReason("upstream closed"));
                return;
            }
            log.error("Data source error: {}", recordId, ex);
        }

        private void scheduleReconnect() {
            // Do not reconnect after stopSimulation removed record/connect info.
            if (!frontendSessions.containsKey(key) || mongoTemplate.findById(recordId, DoeInstanceConnect.class) == null) {
                dataSourceClients.remove(key);
                return;
            }

            int count = attempts.incrementAndGet();
            if (count > 5) {
                log.warn("Give up reconnect: {}", recordId);
                return;
            }

            int delay = Math.min(1 << (count - 1), 60);
            RECONNECT_POOL.schedule(() -> {
                try {
                    if (!frontendSessions.containsKey(key)
                            || mongoTemplate.findById(recordId, DoeInstanceConnect.class) == null) {
                        dataSourceClients.remove(key);
                        return;
                    }
                    if (!isOpen()) {
                        reconnectBlocking();
                    }
                } catch (Exception e) {
                    log.error("Reconnect failed: {}", recordId, e);
                }
            }, delay, TimeUnit.SECONDS);
        }

        void closePermanent() {
            try {
                closeBlocking();
            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
            }
        }
    }
}
