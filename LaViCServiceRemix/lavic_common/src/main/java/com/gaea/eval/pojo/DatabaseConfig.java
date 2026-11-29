package com.gaea.eval.pojo;

import lombok.Data;
import lombok.NoArgsConstructor;

@Data
@NoArgsConstructor
public class DatabaseConfig {
    private String dbUrl;
    private String db;

    public DatabaseConfig(String dbUrl, String db) {
        this.dbUrl = dbUrl;
        this.db = db;
    }
}