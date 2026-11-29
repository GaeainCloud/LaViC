package com.gaea.util;

import org.springframework.beans.factory.annotation.Value;
import org.springframework.stereotype.Component;

/**
 *
 * DirectoryUtil
 * <p>
 *
 * @author LRR
 * @since 2025/5/13
 */
@Component
public class DirectoryUtil {

    @Value("${agent.exportUrl}")
    public String agentDir;

    @Value("${elevation.rootPath}")
    public String elevationRoot;


    @Value("${doe.dataUrl}")
    public String doeDataDir;

    @Value("${doe.resultUrl}")
    public String doeResultDir;

    @Value("${doe.doeDir}")
    public String doeDir;




    @Value("${ai.markitdown}")
    public String markItDown;

}
