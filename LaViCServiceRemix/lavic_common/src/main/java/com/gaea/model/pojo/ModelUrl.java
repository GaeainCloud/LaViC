package com.gaea.model.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.UUID;

/**
 * The type Model url.
 *
 * @Author lrr
 * @Date 2024 /2/20 14:41
 */
@Data
public class ModelUrl {

    /**
     * 模型路径
     */
    @ApiModelProperty("模型路径")
    private String url;

    /**
     * 是否被选中
     */
    @ApiModelProperty("是否被选中")
    private boolean selected =false;

    /**
     * 文件格式
     */
    @ApiModelProperty("文件格式")
    private String mutexType;

    /**
     * 文件大小
     */
    @ApiModelProperty("文件大小")
    private Double fileSize;

    /**
     * 桶
     */
    @ApiModelProperty("桶")
    private String bucket;

    /**
     * 对象key
     */
    @ApiModelProperty("对象key")
    private String ossSig = UUID.randomUUID().toString();

}
