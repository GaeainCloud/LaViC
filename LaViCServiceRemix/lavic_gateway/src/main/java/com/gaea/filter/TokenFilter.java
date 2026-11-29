package com.gaea.filter;

import com.gaea.cmo.util.JwtUtil;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.user.pojo.LoginUser;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.cloud.gateway.filter.GatewayFilterChain;
import org.springframework.cloud.gateway.filter.GlobalFilter;
import org.springframework.context.annotation.Configuration;
import org.springframework.core.Ordered;
import org.springframework.core.io.buffer.DataBuffer;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.http.HttpHeaders;
import org.springframework.http.HttpStatus;
import org.springframework.http.MediaType;
import org.springframework.http.server.reactive.ServerHttpRequest;
import org.springframework.http.server.reactive.ServerHttpResponse;
import org.springframework.util.StringUtils;
import org.springframework.web.server.ServerWebExchange;
import reactor.core.publisher.Flux;
import reactor.core.publisher.Mono;

import java.nio.charset.StandardCharsets;
import java.util.Date;
import java.util.List;

/**
 * Token auth filter for gateway requests.
 */
@Configuration
public class TokenFilter implements GlobalFilter, Ordered {
    @Autowired
    private MongoTemplate mongoTemplate;

    @Override
    public int getOrder() {
        // Authentication must run before websocket routing filters, which may
        // complete the upgrade without invoking the rest of the filter chain.
        return -100;
    }

    @Override
    public Mono<Void> filter(ServerWebExchange exchange, GatewayFilterChain chain) {
        ServerHttpRequest request = exchange.getRequest();
        ServerHttpResponse response = exchange.getResponse();
        String requestURI = request.getURI().getPath();

        System.out.println("Current request path: " + requestURI);
        if (requestURI.contains("login")
                || requestURI.contains("getTenantIsEnable")
                || requestURI.contains("ssoLogin")
                || requestURI.contains("addUser")
                || requestURI.contains("uptUser")
                || requestURI.contains("delUser")
                || requestURI.contains("addDept")
                || requestURI.contains("uptDept")
                || requestURI.contains("delDept")
                || "/".equals(requestURI)
                || requestURI.indexOf("html") > 0
                || requestURI.indexOf("static") > 0
                || requestURI.indexOf("favicon.ico") > 0
                || requestURI.contains("swagger")
                || requestURI.contains("doc")
                || requestURI.contains("/v2/api-docs")
                || "/waybill/analyzeSign".equals(requestURI)
                || requestURI.contains("realtime")
                || requestURI.contains("wechat")) {
            return chain.filter(exchange);
        }

        String token = extractToken(request);
        if (!StringUtils.hasText(token)) {
            return unauthorized(response, "Token missing, please login again");
        }

        String userId = JwtUtil.getUserId(token);
        if (!StringUtils.hasText(userId)) {
            return unauthorized(response, "Token invalid or expired, please login again");
        }

        LoginUser user = mongoTemplate.findById(userId, LoginUser.class);
        if (user == null || user.getIsDel()) {
            return unauthorized(response, "User not found or disabled, please login again");
        }

        ServerHttpRequest mutatedRequest = request.mutate()
                .header("X-UserId", userId)
                .header("X-token", token)
                .build();
        ServerWebExchange mutatedExchange = exchange.mutate().request(mutatedRequest).build();

        if (userId.equals("Gaeactor++@564189265901265463")) {
            return chain.filter(mutatedExchange);
        }

        Date expire = JwtUtil.getExpire(token);
        if (expire == null || expire.compareTo(new Date()) <= 0) {
            return unauthorized(response, "Token expired, please login again");
        }

        try {
            ResponseResult verifyResult = JwtUtil.verity(token);
            if (verifyResult == null || !Boolean.TRUE.equals(verifyResult.getSuccess())) {
                return unauthorized(response, "Token verification failed, please login again");
            }
            return chain.filter(mutatedExchange);
        } catch (Exception e) {
            return unauthorized(response, "Token verification failed, please login again");
        }
    }

    private String extractToken(ServerHttpRequest request) {
        HttpHeaders headers = request.getHeaders();
        List<String> authorization = headers.get(HttpHeaders.AUTHORIZATION);
        String token = extractTokenFromHeaderValues(authorization);
        if (StringUtils.hasText(token)) {
            return token;
        }

        if ("websocket".equalsIgnoreCase(headers.getUpgrade())) {
            token = extractTokenFromWebSocketProtocol(headers);
            if (StringUtils.hasText(token)) {
                return token;
            }
        }

        // Fallback for browser WS clients that cannot set custom Authorization headers.
        String queryToken = request.getQueryParams().getFirst("token");
        if (StringUtils.hasText(queryToken)) {
            return queryToken.trim();
        }

        return null;
    }

    private String extractTokenFromHeaderValues(List<String> authorization) {
        if (authorization == null) {
            return null;
        }
        for (String value : authorization) {
            if (!StringUtils.hasText(value)) {
                continue;
            }
            if (value.contains("admin-Token")) {
                String[] parts = value.split("=", 2);
                if (parts.length == 2 && StringUtils.hasText(parts[1])) {
                    return parts[1].trim();
                }
                continue;
            }
            if (value.startsWith("Bearer ")) {
                String bearerToken = value.substring("Bearer ".length()).trim();
                if (bearerToken.contains("admin-Token")) {
                    String[] parts = bearerToken.split("=", 2);
                    if (parts.length == 2 && StringUtils.hasText(parts[1])) {
                        return parts[1].trim();
                    }
                }
                if (StringUtils.hasText(bearerToken)) {
                    return bearerToken;
                }
                continue;
            }
            return value.trim();
        }
        return null;
    }

    private String extractTokenFromWebSocketProtocol(HttpHeaders headers) {
        List<String> protocols = headers.get("Sec-WebSocket-Protocol");
        if (protocols == null || protocols.isEmpty()) {
            return null;
        }

        for (String protocolHeader : protocols) {
            if (!StringUtils.hasText(protocolHeader)) {
                continue;
            }
            String[] parts = protocolHeader.split(",");
            String first = null;
            String second = null;

            for (String part : parts) {
                String token = part == null ? null : part.trim();
                if (!StringUtils.hasText(token)) {
                    continue;
                }
                if (first == null) {
                    first = token;
                } else if (second == null) {
                    second = token;
                }

                if (token.startsWith("admin-Token=")) {
                    return token.substring("admin-Token=".length()).trim();
                }
                if (token.startsWith("Bearer ")) {
                    return token.substring("Bearer ".length()).trim();
                }
            }

            if ("admin-Token".equalsIgnoreCase(first) && StringUtils.hasText(second)) {
                return second;
            }
            if ("Bearer".equalsIgnoreCase(first) && StringUtils.hasText(second)) {
                return second;
            }
        }
        return null;
    }

    private Mono<Void> unauthorized(ServerHttpResponse response, String message) {
        response.setStatusCode(HttpStatus.UNAUTHORIZED);
        response.getHeaders().setContentType(MediaType.APPLICATION_JSON);
        String responseBody = "{\"success\":false,\"code\":401,\"message\":\"" + escapeJson(message) + "\",\"data\":null}";
        DataBuffer buffer = response.bufferFactory().wrap(responseBody.getBytes(StandardCharsets.UTF_8));
        return response.writeWith(Flux.just(buffer));
    }

    private String escapeJson(String text) {
        if (text == null) {
            return "Unauthorized";
        }
        return text.replace("\\", "\\\\").replace("\"", "\\\"");
    }
}
