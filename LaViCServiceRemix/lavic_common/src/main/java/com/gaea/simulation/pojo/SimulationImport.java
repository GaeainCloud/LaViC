package com.gaea.simulation.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import lombok.Data;

import java.util.List;

/**
 * The type Simulation import.
 */
@Data
@ApiModel("体系推演导入器")
@JsonIgnoreProperties(ignoreUnknown = true)
public class SimulationImport {

    /**
     * 导入器设置
     */
    private ImporterConfig importerConfig;


    /**
     * 导入的源文件路径
     * 支持数据，例如支持文件列表
     */
    private List<String> supportData;

}
