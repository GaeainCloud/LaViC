package com.gaea.doe.pojo;

import io.kubernetes.client.openapi.models.V1ContainerPort;
import io.swagger.annotations.ApiModel;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;

/**
 * The type Doe instance connect.
 */
@Data
@AllArgsConstructor
@NoArgsConstructor
@Document(collection = "DoeInstanceConnect") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("想定对应的连接信息")
public class DoeInstanceConnect {

    @Id
    private String recordSig;

    private String scenarioSig;

    private String scenarioName;

    private String recordName ="运行_0";

    private String doeResultSig;

    private String doeConfigSig;

    private String reviewSig;

    private List<ContainerPort> ports;

    private String status;
}
