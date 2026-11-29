package com.gaea.util.model;

import org.springframework.beans.factory.annotation.Value;
import org.springframework.stereotype.Component;

/**
 * The type Model util.
 */
@Component
public class ModelUtil {
    /**
     * The Model path.
     */
    @Value("${model.zipPath}")
    public String modelPath;


    @Value("${model.tempPath}")
    public String tempFile;
}
