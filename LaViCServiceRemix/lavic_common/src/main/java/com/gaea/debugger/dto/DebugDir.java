package com.gaea.debugger.dto;

import lombok.Data;

import java.util.List;

/**
 * debugDir
 * <p>
 *
 * @author LRR
 * @since 2025/3/7
 */
@Data
public class DebugDir {

    private String rootdir;

    private String reviewsig;

    private List<String> subdirs;
}
