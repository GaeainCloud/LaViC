package com.gaea.util;

import org.springframework.beans.factory.annotation.Value;
import org.springframework.stereotype.Component;

/**
 * The type Center util.
 */
@Component
public class CenterUtil {
    /**
     * 是否开启中央服务器
     */
    @Value("${center.enable}")
    public Boolean centralServerEnable;

    /**
     * 是否向中央服务器同步数据
     */
    @Value("${center.sync}")
    public Boolean centralServerSync;

    /**
     * 中央服务器地址
     */
    @Value("${center.url}")
    public String centralServerUrl;


}
