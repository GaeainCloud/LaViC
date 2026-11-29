package com.gaea.doe.gaeactor;

import lombok.Data;

/**
 * gaeactor 启动状态
 */
@Data
public class GaeactorStatus {

    private String status;

    private String[] moudleready;

    private String[] moudleunready;
}
