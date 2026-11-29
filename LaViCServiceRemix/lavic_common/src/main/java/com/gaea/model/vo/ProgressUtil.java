package com.gaea.model.vo;

import lombok.Data;

/**
 * The type Progress util.
 */
@Data
public class ProgressUtil {
    /**
     * 导出进度
     */
    public static double exportProgress = 0.0 ;

    /**
     * 导出信息
     */
    public static String exportMessage =  "";

    /**
     * 导入进度
     */
    public static double importProgress = 0.0 ;

    /**
     * 导入信息
     */
    public static String importMessage =  "";

}
