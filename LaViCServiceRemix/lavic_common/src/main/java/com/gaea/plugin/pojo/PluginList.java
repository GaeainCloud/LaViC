package com.gaea.plugin.pojo;

import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.List;

/**
 * PluginList
 * <p>
 *
 * @Description: TODO
 * @author：LRR
 * @date：2025/1/15
 */
@Data
@NoArgsConstructor
@AllArgsConstructor
public class PluginList {
    private List<Plugin> plugins;
}
