package com.gaea.doe.redis;

import lombok.Data;

@Data
public class StatusContent {
    private String status;
    private String resultFilePath;
    private String content;
}
