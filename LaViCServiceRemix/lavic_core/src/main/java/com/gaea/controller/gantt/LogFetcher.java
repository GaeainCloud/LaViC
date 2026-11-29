package com.gaea.controller.gantt;

import org.glassfish.tyrus.client.ClientManager;

import javax.websocket.*;
import java.net.URI;
import java.util.ArrayList;
import java.util.List;

@ClientEndpoint
public class LogFetcher {

    private static List<String> data = new ArrayList<>();

    // 连接建立时调用
    @OnOpen
    public void onOpen(Session session) {
        System.out.println("连接已建立");
        try {
            session.getBasicRemote().sendText("hello"); // 发送"hello"消息
        } catch (Exception e) {
            e.printStackTrace();
        }
    }

    // 接收到消息时调用
    @OnMessage
    public void onMessage(String message) {
        System.out.println("收到消息: " + message);
        data.add(message); // 将收到的消息添加到 data 列表中
    }

    // 连接关闭时调用
    @OnClose
    public void onClose(Session session) {
        System.out.println("连接已关闭");
    }

    // 出现错误时调用
    @OnError
    public void onError(Session session, Throwable throwable) {
        throwable.printStackTrace();
    }

    public static void main(String[] args) {
        try {
            // 创建 WebSocket 客户端并连接到指定的 URL
            String uri = "ws://127.0.0.1:18090";  // 替换成实际的 WebSocket 服务器 URL
            ClientManager client = ClientManager.createClient();
            client.connectToServer(LogFetcher.class, URI.create(uri));

            // 等待 WebSocket 连接关闭
            Thread.sleep(5000);  // 这里可以根据实际需要调整等待时间
        } catch (Exception e) {
            e.printStackTrace();
        }
    }
}