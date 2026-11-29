package com.gaea.plugin.pojo.csplugin;

import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

/**
 * The type Protocol.
 */
@Data
@AllArgsConstructor
@NoArgsConstructor
public class Protocol {
    private String protocolKey;

    private FrameDefinition frameDefinition;

    private Engine engine;
}
