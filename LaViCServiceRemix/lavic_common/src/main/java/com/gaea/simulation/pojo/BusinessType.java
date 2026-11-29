package com.gaea.simulation.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

/**
 * BusinessType
 * <p>
 * @author LRR
 * @since 2025/12/16
 */
@Data
@Document(collection = "BusinessType") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("业务类型")
@JsonIgnoreProperties(ignoreUnknown = true)
@NoArgsConstructor
@AllArgsConstructor
public class BusinessType {

    /**
     * id
     */
    @Id
    private String typeSig = SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 业务类型名称
     */
    private String typeName;

    /**
     * 想定的业务类型还是仿真模型的业务类型
     * Agent
     * Simulation
     */
    private String typeTag;
}
