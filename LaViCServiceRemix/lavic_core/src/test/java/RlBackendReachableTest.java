
import lombok.extern.slf4j.Slf4j;
import org.java_websocket.client.WebSocketClient;
import org.java_websocket.handshake.ServerHandshake;

import java.net.URI;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;

/**
 * 一键测试：RlServerHandler 能否连到 RL 后端
 * 1. 把 RlServerHandler 里配置的 rl.ws-url 作为参数传进来（默认 ws://127.0.0.1:9000/rl）
 * 2. 5 秒内连上即打印 SUCCESS，否则 TIMEOUT
 */
@Slf4j
public class RlBackendReachableTest {

    public static void main(String[] args) throws Exception {
        String url = System.getProperty("rl.ws-url", "ws://192.168.31.104:8000/rl_231640333352378368");
        log.info("Testing RL backend: {}", url);

        CountDownLatch latch = new CountDownLatch(1);
        boolean[] ok = {false};

        WebSocketClient client = new WebSocketClient(URI.create(url)) {
            @Override
            public void onOpen(ServerHandshake handshake) {
                ok[0] = true;
                log.info("✅ RL backend reachable !  code={}", handshake.getHttpStatus());
                latch.countDown();
                close();
            }

            @Override
            public void onMessage(String message) {
                System.out.println(message);
            }

            @Override
            public void onClose(int code, String reason, boolean remote) {
                latch.countDown();
            }

            @Override
            public void onError(Exception ex) {
                log.error("❌ RL backend error: {}", ex.getMessage());
                latch.countDown();
            }
        };

        client.connect();
        boolean finished = latch.await(5, TimeUnit.SECONDS);
        if (!finished || !ok[0]) {
            log.warn("⏰ RL backend unreachable within 5s");
            System.exit(1);   // 非 0 表示失败，可放到 CI
        }
        log.info("SUCCESS");
        System.exit(0);
    }
}