package com.gaea.util.redis;

import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

/**
 * The type Redis data.
 */
@Data
@AllArgsConstructor
@NoArgsConstructor
public class RedisData {
    private String ip;
    private int port;
    private String recordSig;
    private RedisThread thread;
}
