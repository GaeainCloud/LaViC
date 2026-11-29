package com.gaea.user.pojo;

import io.swagger.annotations.ApiModel;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

/**
 * The type Tenant agent.
 */
@Data
@Document(collection = "TenantAgent") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("租户和Agent对应表")
@NoArgsConstructor
@AllArgsConstructor
public class TenantAgent {
    @Id
    private String id;
    private String tenantId;
    private String agentKey;
    private String agentName;
    private String createUser;

    /**
     * Instantiates a new Tenant agent.
     *
     * @param tenantId   the tenant id
     * @param agentKey   the agent key
     * @param agentName  the agent name
     * @param createUser the create user
     */
    public TenantAgent(String tenantId, String agentKey,String agentName,String createUser) {
        this.agentKey = agentKey;
        this.tenantId = tenantId;
        this.agentName = agentName;
        this.createUser = createUser;
    }
}
