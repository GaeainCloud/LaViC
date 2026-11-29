package com.gaea.util;

import org.springframework.beans.factory.annotation.Value;
import org.springframework.stereotype.Component;

/**
 * The type Common data.
 */
@Component
public class CommonData {
    /**
     * The Git enable.
     */
    @Value("${gitlab.enable}")
    public Boolean gitEnable;
}
