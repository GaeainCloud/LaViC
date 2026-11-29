package com.gaea.cmo.util;

import org.springframework.stereotype.Component;

import java.util.UUID;

/**
 * The type Snowflake id generator.
 */
@Component
public class SnowflakeIdGenerator {
    private final long workerId;
    private final long epoch = 1704038400L; // 起始时间戳，可以根据需要进行调整
    private long sequence = 0L;
    private final long workerIdBits = 5L;
    private final long maxWorkerId = -1L ^ (-1L << workerIdBits);
    private final long sequenceBits = 12L;

    private final long workerIdShift = sequenceBits;
    private final long timestampLeftShift = sequenceBits + workerIdBits;
    private final long sequenceMask = -1L ^ (-1L << sequenceBits);
    private long lastTimestamp = -1L;

    private static final SnowflakeIdGenerator instance = new SnowflakeIdGenerator(); // 机器ID为1

    /**
     * Gets instance.
     *
     * @return the instance
     */
    public static SnowflakeIdGenerator getInstance() {
        return instance;
    }

    private long generateWorkerId() {
        try {
            // 使用主机信息生成唯一的 workerId
//            String hostName = InetAddress.getLocalHost().getHostName();
            UUID uuid = UUID.randomUUID();
            int hashCode = uuid.hashCode();

            return (hashCode & maxWorkerId);
        } catch (Exception e) {
            throw new RuntimeException("Failed to generate workerId", e);
        }
    }

    /**
     * Instantiates a new Snowflake id generator.
     */
    public SnowflakeIdGenerator() {
        long workerId = generateWorkerId();
        if (workerId > maxWorkerId || workerId < 0) {
            throw new IllegalArgumentException("Worker ID can't be greater than " + maxWorkerId + " or less than 0");
        }
        this.workerId = workerId;
    }

    /**
     * Next id string.
     *
     * @return the string
     */
    public synchronized String nextId() {
        long timestamp = System.currentTimeMillis();

        if (timestamp < lastTimestamp) {
            throw new RuntimeException("Clock moved backwards. Refusing to generate ID");
        }

        if (timestamp == lastTimestamp) {
            sequence = (sequence + 1) & sequenceMask;
            if (sequence == 0) {
                // Sequence overflow, wait until next millisecond
                timestamp = tilNextMillis(lastTimestamp);
            }
        } else {
            sequence = 0L;
        }

        lastTimestamp = timestamp;

        Long id = ((timestamp - epoch) << timestampLeftShift) |
                (workerId << workerIdShift) |
                sequence;

        return id.toString();
    }

    private long tilNextMillis(long lastTimestamp) {
        long timestamp = System.currentTimeMillis();
        while (timestamp <= lastTimestamp) {
            timestamp = System.currentTimeMillis();
        }
        return timestamp;
    }

    /**
     * The entry point of application.
     *
     * @param args the input arguments
     */
    public static void main(String[] args) {
        // 创建雪花算法ID生成器，传入工作节点ID
        SnowflakeIdGenerator generator = new SnowflakeIdGenerator();


        for (int i = 0; i < 5; i++) {
            // 生成唯一ID
            String uniqueId = generator.nextId();
            System.out.println(uniqueId);
        }
    }
}
