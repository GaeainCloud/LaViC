package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import lombok.Data;

import java.util.ArrayList;
import java.util.List;

/**
 * ClusterComm
 * <p>
 *
 * @author LRR
 * @since 2025/3/4
 */
@Data
@ApiModel("仿真模型集群通信")
@JsonIgnoreProperties(ignoreUnknown = true)
public class ClusterComm {
    private List<Object> clusterOptionalPlugins = new ArrayList<>();
}
