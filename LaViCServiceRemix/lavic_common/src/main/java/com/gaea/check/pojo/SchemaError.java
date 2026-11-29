package com.gaea.check.pojo;

import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

/**
 * The type Schema error.
 */
@AllArgsConstructor
@NoArgsConstructor
@Data
public class SchemaError {
    private String jsonPath;
    private String detail;

    // 构造函数、Getters 和 Setters 略...

    @Override
    public String toString() {
        return "SchemaError{" +
               "jsonPath='" + jsonPath + '\'' +
               ", detail='" + detail + '\'' +
               '}';
    }
}