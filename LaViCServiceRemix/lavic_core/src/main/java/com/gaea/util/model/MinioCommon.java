package com.gaea.util.model;

import org.springframework.beans.factory.annotation.Value;
import org.springframework.stereotype.Component;

/**
 *  将minio信息传递给评估
 *
 * @author LRR
 * @since 2025/3/25
 */
@Component
public class MinioCommon {
    @Value("${minio.endpoint}")
    public String endpoint;
    @Value("${minio.port}")
    public Integer port;
    @Value("${minio.accessKey}")
    public String accessKey;
    @Value("${minio.secretKey}")
    public String secretKey;
    @Value("${minio.bucketName}")
    public String bucketName;
    @Value("${minio.logPath}")
    public String logPath;
}
