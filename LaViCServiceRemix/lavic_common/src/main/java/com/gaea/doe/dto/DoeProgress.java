package com.gaea.doe.dto;

import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

/**
 * The type Do e progress.
 */
@Data
@AllArgsConstructor
@NoArgsConstructor
public class DoeProgress {


    /**
     * fail :失败
     * step_info: 过程中
     * success: 成功
     */
    private String type;

    private String info;

    private Double progress;
}
