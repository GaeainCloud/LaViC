package com.gaea.ai.dto;

import lombok.Data;
import lombok.NoArgsConstructor;

/**
 * MsgResponse
 * <p>
 *
 * @author LRR
 * @since 2025/5/13
 */
@Data
@NoArgsConstructor
public class MsgResponse {

    private String type;

    private String role;

    private Object content;

    private String node;

    public MsgResponse(String type, String role, Object content, String node) {
        this.type = type;
        this.role = role;
        this.content = content;
        this.node = node;
    }
}
