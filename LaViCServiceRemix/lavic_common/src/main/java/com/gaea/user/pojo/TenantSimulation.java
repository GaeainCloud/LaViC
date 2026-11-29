package com.gaea.user.pojo;

import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

/**
 * The type Tenant simulation.
 */
@Data
@Document(collection = "TenantSimulation") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("租户和想定对应表")
@AllArgsConstructor
@NoArgsConstructor
public class TenantSimulation {
    @Id
    private String id = "ts_"+ SnowflakeIdGenerator.getInstance().nextId();
    private String tenantId;
    private String simulationId;
    private String simulationName;

    /**
     * Instantiates a new Tenant simulation.
     *
     * @param tenantId       the tenant id
     * @param simulationId   the simulation id
     * @param simulationName the simulation name
     */
    public TenantSimulation(String tenantId, String simulationId,String simulationName) {
        this.tenantId = tenantId;
        this.simulationId = simulationId;
        this.simulationName = simulationName;
    }
}
