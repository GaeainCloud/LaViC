package com.gaea.client;

import org.junit.jupiter.api.Test;

import java.net.URI;

import static org.junit.jupiter.api.Assertions.assertEquals;

class WebSocketServerHandlerTest {

    @Test
    void disablesProtocolPingTimeoutForGaeactorDataSource() {
        WebSocketServerHandler handler = new WebSocketServerHandler();

        WebSocketServerHandler.DataSourceClient client = handler.new DataSourceClient(
                "record-1",
                "record-1_connect",
                URI.create("ws://127.0.0.1:30002/")
        );

        assertEquals(0, client.getConnectionLostTimeout());
    }
}
