package com.gaea.doe.neo4j;

import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;
import java.util.Map;

/**
 * The type Ooda triangle.
 */
@Data
@AllArgsConstructor
@NoArgsConstructor
@Document(collection = "OODA") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("OODA环")
public class OODATriangle {
    @Id
    private String id = "ooda_"+ SnowflakeIdGenerator.getInstance().nextId().toString();
    /**
     * The Node ids.
     */
    List<Long> nodeIds;
    private String recordSig;
    private Map<String,String> Snapshot;

}
