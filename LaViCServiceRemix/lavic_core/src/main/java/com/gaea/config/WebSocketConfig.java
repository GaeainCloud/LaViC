package com.gaea.config;

import com.gaea.client.RlServerHandler;
import com.gaea.client.WebSocketServerHandler;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.context.annotation.Configuration;
import org.springframework.web.socket.config.annotation.EnableWebSocket;
import org.springframework.web.socket.config.annotation.WebSocketConfigurer;
import org.springframework.web.socket.config.annotation.WebSocketHandlerRegistry;

import javax.annotation.PostConstruct;

@Configuration
public class WebSocketConfig implements WebSocketConfigurer {

    @Autowired   // ← 由 Spring 注入已存在的 Bean
    private WebSocketServerHandler gaeactorHandler;

    @Autowired   // ← 由 Spring 注入已存在的 Bean
    private RlServerHandler rlServerHandler;

    @Override
    public void registerWebSocketHandlers(WebSocketHandlerRegistry registry) {
        registry.addHandler(gaeactorHandler, "/connect/{recordId}","/review/{recordId}","/log/{recordId}")
                .setAllowedOrigins("*");
        registry.addHandler(rlServerHandler, "/rl/{recordId}")
                .setAllowedOriginPatterns("*");
    }

    @PostConstruct
    public void init() {
        System.out.println("🔍 WebSocketConfig 被加载");
        System.out.println("gaeactorHandler = " + gaeactorHandler);   // 必须非 null
        System.out.println("rlHandler = " + rlServerHandler);   // 必须非 null
    }
}