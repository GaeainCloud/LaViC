package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.pojo.SimulationStatus;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

/**
 * RelatedSimulation
 * <p>
 * @author LRR
 * @since 2025/6/19
 */
@Data
@Document(collection = "Simulation") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("体系推演对象")
@JsonIgnoreProperties(ignoreUnknown = true)
public class RelatedSimulation {
    /**
     * 体系推演指纹
     */
    @Id
    @ApiModelProperty("体系推演指纹")
    private String simulationSig = "sostep_" + SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 体系推演名称
     */
    @ApiModelProperty("体系推演名称")
    private String simulationName = "";

    /**
     * 想定图片
     */
    @ApiModelProperty("想定图片")
    private String iconUrl;

    /**
     * 体系推演描述
     */
    @ApiModelProperty("体系推演描述")
    private String simulationNote = "";

    /**
     * 想定运行状态
     */
    @ApiModelProperty("想定运行状态")
    private String simulationStatus = SimulationStatus.UNSTART;


    @ApiModelProperty("创建信息")
    private Audit audit;


}
