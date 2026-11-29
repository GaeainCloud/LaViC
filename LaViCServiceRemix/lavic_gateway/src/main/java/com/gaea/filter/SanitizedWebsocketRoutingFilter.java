package com.gaea.filter;

import org.reactivestreams.Publisher;
import org.springframework.beans.factory.ObjectProvider;
import org.springframework.cloud.gateway.filter.GatewayFilterChain;
import org.springframework.cloud.gateway.filter.GlobalFilter;
import org.springframework.cloud.gateway.filter.headers.HttpHeadersFilter;
import org.springframework.cloud.gateway.support.ServerWebExchangeUtils;
import org.springframework.core.Ordered;
import org.springframework.http.HttpHeaders;
import org.springframework.http.server.reactive.ServerHttpRequest;
import org.springframework.stereotype.Component;
import org.springframework.util.StringUtils;
import org.springframework.web.reactive.socket.CloseStatus;
import org.springframework.web.reactive.socket.WebSocketHandler;
import org.springframework.web.reactive.socket.WebSocketMessage;
import org.springframework.web.reactive.socket.WebSocketSession;
import org.springframework.web.reactive.socket.client.WebSocketClient;
import org.springframework.web.reactive.socket.server.WebSocketService;
import org.springframework.web.server.ServerWebExchange;
import reactor.core.publisher.Flux;
import reactor.core.publisher.Mono;

import java.net.URI;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Map;

@Component
public class SanitizedWebsocketRoutingFilter implements GlobalFilter, Ordered {
    private static final String SEC_WEBSOCKET_PROTOCOL = "Sec-WebSocket-Protocol";

    private final WebSocketClient webSocketClient;
    private final WebSocketService webSocketService;
    private final ObjectProvider<List<HttpHeadersFilter>> headersFiltersProvider;
    private volatile List<HttpHeadersFilter> headersFilters;

    public SanitizedWebsocketRoutingFilter(WebSocketClient webSocketClient,
                                           WebSocketService webSocketService,
                                           ObjectProvider<List<HttpHeadersFilter>> headersFiltersProvider) {
        this.webSocketClient = webSocketClient;
        this.webSocketService = webSocketService;
        this.headersFiltersProvider = headersFiltersProvider;
    }

    @Override
    public int getOrder() {
        return Ordered.LOWEST_PRECEDENCE - 2;
    }

    @Override
    public Mono<Void> filter(ServerWebExchange exchange, GatewayFilterChain chain) {
        changeSchemeIfIsWebSocketUpgrade(exchange);
        URI requestUrl = exchange.getRequiredAttribute(ServerWebExchangeUtils.GATEWAY_REQUEST_URL_ATTR);
        String scheme = requestUrl.getScheme();

        if (ServerWebExchangeUtils.isAlreadyRouted(exchange)
                || (!"ws".equalsIgnoreCase(scheme) && !"wss".equalsIgnoreCase(scheme))) {
            return chain.filter(exchange);
        }

        ServerWebExchangeUtils.setAlreadyRouted(exchange);

        ServerHttpRequest request = exchange.getRequest();
        HttpHeaders requestHeaders = request.getHeaders();
        HttpHeaders filteredHeaders = getFilteredHeaders(exchange);

        List<String> frontendProtocols = getProtocols(requestHeaders);
        WebSocketHandler proxyHandler = new SanitizedProxyWebSocketHandler(
                requestUrl, webSocketClient, filteredHeaders, frontendProtocols);
        return webSocketService.handleRequest(exchange, proxyHandler);
    }

    private HttpHeaders getFilteredHeaders(ServerWebExchange exchange) {
        HttpHeaders filteredHeaders = HttpHeadersFilter.filterRequest(getHeadersFilters(), exchange);
        HttpHeaders sanitizedHeaders = new HttpHeaders();
        sanitizedHeaders.addAll(filteredHeaders);
        sanitizedHeaders.remove(HttpHeaders.HOST);
        Boolean preserveHost = exchange.getAttributeOrDefault(
                ServerWebExchangeUtils.PRESERVE_HOST_HEADER_ATTRIBUTE, Boolean.FALSE);
        if (Boolean.TRUE.equals(preserveHost)) {
            String host = exchange.getRequest().getHeaders().getFirst(HttpHeaders.HOST);
            if (StringUtils.hasText(host)) {
                sanitizedHeaders.add(HttpHeaders.HOST, host);
            }
        }

        List<String> headerNames = new ArrayList<>(sanitizedHeaders.keySet());
        for (String headerName : headerNames) {
            if (headerName != null && headerName.toLowerCase().startsWith("sec-websocket")) {
                sanitizedHeaders.remove(headerName);
            }
        }
        return sanitizedHeaders;
    }

    private List<HttpHeadersFilter> getHeadersFilters() {
        if (headersFilters == null) {
            headersFilters = headersFiltersProvider.getIfAvailable(ArrayList::new);
        }
        return headersFilters;
    }

    private List<String> getProtocols(HttpHeaders headers) {
        List<String> protocolHeaders = headers.get(SEC_WEBSOCKET_PROTOCOL);
        if (protocolHeaders == null || protocolHeaders.isEmpty()) {
            return Collections.emptyList();
        }

        List<String> protocols = new ArrayList<>();
        for (String header : protocolHeaders) {
            if (!StringUtils.hasText(header)) {
                continue;
            }
            String[] values = StringUtils.tokenizeToStringArray(header, ",");
            if (values != null) {
                Collections.addAll(protocols, values);
            }
        }
        return protocols;
    }

    private void changeSchemeIfIsWebSocketUpgrade(ServerWebExchange exchange) {
        URI requestUrl = exchange.getRequiredAttribute(ServerWebExchangeUtils.GATEWAY_REQUEST_URL_ATTR);
        String scheme = requestUrl.getScheme();
        String upgrade = exchange.getRequest().getHeaders().getUpgrade();

        if (!"WebSocket".equalsIgnoreCase(upgrade)) {
            return;
        }
        if (!"http".equalsIgnoreCase(scheme) && !"https".equalsIgnoreCase(scheme)) {
            return;
        }

        String wsScheme = "https".equalsIgnoreCase(scheme) ? "wss" : "ws";
        URI wsRequestUrl = org.springframework.web.util.UriComponentsBuilder.fromUri(requestUrl)
                .scheme(wsScheme)
                .build(ServerWebExchangeUtils.containsEncodedParts(requestUrl))
                .toUri();
        Map<String, Object> attributes = exchange.getAttributes();
        attributes.put(ServerWebExchangeUtils.GATEWAY_REQUEST_URL_ATTR, wsRequestUrl);
    }

    private static final class SanitizedProxyWebSocketHandler implements WebSocketHandler {
        private final URI url;
        private final WebSocketClient client;
        private final HttpHeaders headers;
        private final List<String> frontendSubProtocols;

        private SanitizedProxyWebSocketHandler(URI url,
                                               WebSocketClient client,
                                               HttpHeaders headers,
                                               List<String> frontendSubProtocols) {
            this.url = url;
            this.client = client;
            this.headers = headers;
            this.frontendSubProtocols = frontendSubProtocols == null
                    ? Collections.emptyList()
                    : frontendSubProtocols;
        }

        @Override
        public List<String> getSubProtocols() {
            return frontendSubProtocols;
        }

        @Override
        public Mono<Void> handle(WebSocketSession session) {
            return client.execute(url, headers, new DownstreamProxyHandler(session));
        }
    }

    private static final class DownstreamProxyHandler implements WebSocketHandler {
        private final WebSocketSession frontendSession;

        private DownstreamProxyHandler(WebSocketSession frontendSession) {
            this.frontendSession = frontendSession;
        }

        @Override
        public List<String> getSubProtocols() {
            return Collections.emptyList();
        }

        @Override
        public Mono<Void> handle(WebSocketSession downstreamSession) {
            Mono<Void> serverClose = downstreamSession.closeStatus()
                    .filter(status -> frontendSession.isOpen())
                    .flatMap(frontendSession::close);
            Mono<Void> clientClose = frontendSession.closeStatus()
                    .filter(status -> downstreamSession.isOpen())
                    .flatMap(downstreamSession::close);

            Mono.when(serverClose, clientClose).subscribe();

            Mono<Void> forwardToServer = downstreamSession.send(forwardMessages(frontendSession.receive()));
            Mono<Void> forwardToClient = frontendSession.send(forwardMessages(downstreamSession.receive()));
            return Mono.zip(forwardToServer, forwardToClient).then();
        }

        private Publisher<WebSocketMessage> forwardMessages(Flux<WebSocketMessage> messages) {
            return messages.doOnNext(WebSocketMessage::retain);
        }
    }
}
