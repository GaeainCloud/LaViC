package com.gaea.util;

import org.springframework.beans.factory.annotation.Value;
import org.springframework.stereotype.Component;

/**
 * @Author lrr
 * @Date 2023/5/18 10:23
 */
@Component
public class CommonData {
    public static int PROGRESS=0;

    @Value("${hgt.file}")
    public  String hgtFile;
}
