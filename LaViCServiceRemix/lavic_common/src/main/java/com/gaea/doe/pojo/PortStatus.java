package com.gaea.doe.pojo;

import io.swagger.annotations.ApiModel;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

/**
 * The type Port status.
 */
@Data
@Document(collection = "PortStatus") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("端口信息")
@AllArgsConstructor
@NoArgsConstructor
public class PortStatus {
    /**
     * 端口信息
     */
    @Id
    private Integer port;

    /**
     * 状态
     * true 为已用
     * false 为可用
     */
    private boolean status;

    /**
     * 是否为最大值
     */
    private boolean max = false;
}
