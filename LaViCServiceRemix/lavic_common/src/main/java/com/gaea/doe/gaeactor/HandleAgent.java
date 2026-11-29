package com.gaea.doe.gaeactor;

import lombok.Data;

import java.util.List;

/**
 * HandleAgent
 * <p>
 * @author LRR
 * @since 2025/12/31
 */
@Data
public class HandleAgent {
    private String handleId;

    private String targetId;

    private List<String> handleagentsId;

}
