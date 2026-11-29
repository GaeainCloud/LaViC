package com.gaea.eval.pojo;

import lombok.Data;
import lombok.NoArgsConstructor;

@Data
@NoArgsConstructor
public class ExportConfig {

    private String endpoint;

    private Integer port;

    private String accessKey;

    private String secretKey;

    private String bucketName;


    private String filePath;

    public ExportConfig(String endpoint, Integer port, String accessKey, String secretKey, String bucketName, String filePath) {
        this.endpoint = endpoint;
        this.port = port;
        this.accessKey = accessKey;
        this.secretKey = secretKey;
        this.bucketName = bucketName;
        this.filePath = filePath;
    }
}
