package com.gaea.simulation.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import lombok.Data;

/**
 * 导入器设置
 */
@Data
@ApiModel("体系推演退出判据列表结果汇总表达式")
@JsonIgnoreProperties(ignoreUnknown = true)
public class ImporterConfig {

    /**
     * 导入器名称
     */
    private String importerName;

    /**
     * 导入器参数
     */
    private String importingParams;

}
