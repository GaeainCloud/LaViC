package com.gaea.check.pojo;

import com.fasterxml.jackson.annotation.JsonProperty;
import com.github.dockerjava.api.model.ContainerHostConfig;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * The type Lavic service.
 */
@Data
public class LavicService {
    /**
     * pending  准备中
     * running  运行中
     * exited   已关闭
     * none     无服务
     * portMismatch 配置的端口信息与实际启动的端口不匹配
     */
    @ApiModelProperty("服务状态")
    @JsonProperty("Created")
    private Long created;

    /**
     * 容器Id
     */
    @ApiModelProperty("容器ID")
    @JsonProperty("Id")
    private String id;

    /**
     * 容器镜像名称
     */
    @ApiModelProperty("容器镜像名称")
    @JsonProperty("Image")
    private String image;

    /**
     * 容器镜像ID
     */
    @ApiModelProperty("容器镜像ID")
    @JsonProperty("ImageID")
    private String imageId;

    /**
     * 容器名称
     */
    @ApiModelProperty("容器名称")
    @JsonProperty("Names")
    private String[] names;

    /**
     * 容器运行时间
     */
    @ApiModelProperty("容器运行时间")
    @JsonProperty("Status")
    private String status;


    /**
     * 容器状态
     */
    @ApiModelProperty("容器状态")
    @JsonProperty("State")
    private String state;

    /**
     * 容器配置信息
     */
    @ApiModelProperty("容器配置信息")
    @JsonProperty("HostConfig")
    private ContainerHostConfig hostConfig;


    /**
     * 共享内存信息
     */
    @ApiModelProperty("共享内存信息")
    @JsonProperty("sharedMemoryInfo")
    private SharedMemoryInfo sharedMemoryInfo;

}
