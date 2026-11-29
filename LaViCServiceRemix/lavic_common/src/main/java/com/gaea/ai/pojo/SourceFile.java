package com.gaea.ai.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

/**
 * SourceFile
 * <p>
 *
 * @author LRR
 * @since 2025/5/19
 */
@Data
@NoArgsConstructor
@AllArgsConstructor
public class SourceFile {
    /**
     * 原文件名
     */
    @ApiModelProperty("原文件名")
    private String sourceFileName;

    /**
     * 文件链接
     */
    @ApiModelProperty("文件链接")
    private String sourceFileUrl;

    /**
     * 文件类型
     */
    @ApiModelProperty("文件类型")
    private String sourceFileType;

    /**
     * 文件大小
     */
    @ApiModelProperty("文件大小")
    private String sourceFileSize;

    /**
     * 文件内容
     */
    @ApiModelProperty("文件内容")
    private String sourceFileContent;

}
