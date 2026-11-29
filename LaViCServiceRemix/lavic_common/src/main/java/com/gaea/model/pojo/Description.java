package com.gaea.model.pojo;

import lombok.Data;

import java.util.List;

/**
 * The type Description.
 *
 * @Author lrr
 * @Date 2023 /7/12 13:42
 */
@Data
public class Description {
    /**
     * 标签
     */
    private List<String> labels;

    /**
     * 预览
     */
    private List<String> previews;
}
