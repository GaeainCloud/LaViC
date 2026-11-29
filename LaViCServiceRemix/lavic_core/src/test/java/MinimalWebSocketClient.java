import org.java_websocket.client.WebSocketClient;
import org.java_websocket.handshake.ServerHandshake;

import java.net.URI;
import java.nio.ByteBuffer;
import java.util.HashMap;
import java.util.Map;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;

/**
 * 极简WebSocket客户端 - 一行代码连接
 */
public class MinimalWebSocketClient {

    public static void main(String[] args) throws Exception {
        String recordId = "sr_232119556374663168";          // 与 MongoDB 一致
        URI uri = new URI("ws://192.168.31.154:7980/api/v1/lavic-core/connect/" + recordId);
//        URI uri = new URI("ws://192.168.31.218:7980/api/v1/lavic-core/rl/" + recordId);
//        URI uri = new URI("ws://192.168.31.154:30002/");


        // 或者添加Header
        Map<String, String> headers = new HashMap<>();
        headers.put("Authorization", "Bearer REPLACE_WITH_ADMIN_TOKEN");

        CountDownLatch latch = new CountDownLatch(1);

        WebSocketClient client = new WebSocketClient(uri) {
            @Override
            public void onOpen(ServerHandshake handshake) {
                System.out.println("✅ 连接成功，等待数据推送 ...");
                sendSubscribeMessage();
            }

            private void sendSubscribeMessage() {
                try {
                    String[] messages = {
                            "123456",
                            "{\"recordId\":\"" + "123456" + "\"}",
                            "{\"action\":\"subscribe\",\"recordId\":\"" + "123456" + "\"}"
                    };
                    for (String msg : messages) {
                        send(msg);
                        Thread.sleep(500);
                    }
                } catch (Exception e) {

                    close(); // 触发 onClose -> 重连
                }
            }



            @Override
            public void onMessage(String message) {
                // 打印后端推送的每一条消息（与浏览器完全一致）
                System.out.println("📨 收到推送：" + message);
            }
            @Override
            public void onMessage(ByteBuffer bytes) {
                byte[] data = new byte[bytes.remaining()];
                bytes.get(data);
                System.out.println("📦 二进制: " + data.length + " bytes");

                // 打印HEX
                if (data.length > 0) {
                    System.out.print("    HEX: ");
                    for (int i = 0; i < Math.min(data.length, 16); i++) {
                        System.out.printf("%02X ", data[i]);
                    }
                    if (data.length > 16) {
                        System.out.print("...");
                    }
                    System.out.println();
                }
            }


            @Override
            public void onClose(int code, String reason, boolean remote) {
                System.out.printf("🔴 连接关闭：code=%d, reason=%s, remote=%b%n", code, reason, remote);
                latch.countDown();
            }

            @Override
            public void onError(Exception ex) {
                System.err.println("❌ 连接错误：" + ex.getMessage());
                latch.countDown();
            }
        };

        client.connectBlocking(5, TimeUnit.SECONDS); // 5 秒超时
        latch.await();                                 // 保持运行直到断开
    }
}
