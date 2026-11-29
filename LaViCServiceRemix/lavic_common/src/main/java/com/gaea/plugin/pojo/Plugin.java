package com.gaea.plugin.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.fasterxml.jackson.annotation.JsonIgnoreType;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.List;

/**
 * The type Plugin.
 */
@Data
@AllArgsConstructor
@NoArgsConstructor
@JsonIgnoreProperties(ignoreUnknown = true)
public class Plugin {

    /**
     * 插件类型
     *     vardecorator - 变量装饰器
     *     cognitivecluster - 认知集群
     *     commcluster - 通信集群
     *     freqdist - 频率分布
     *     pathplanner - 路径规划器
     *     dynamics - 动力学
     *     freqhopping - 频率跳变
     *     rscheduler - 资源调度器
     *     rcs - 雷达截面积（Radar Cross Section）
     *     gaingraph - 增益图
     *     heightevent - 高度事件
     *     propagator - 传播模型
     *     sensorcluster - 传感器集群
     *     sensorfusionunit - 传感器融合单元
     */
//    @JsonProperty("plugintype")
    private String pluginType;

    /**
     * 插件实例
     */
//    @JsonProperty("plugininstances")
    private List<PluginInstance> pluginInstances;
}