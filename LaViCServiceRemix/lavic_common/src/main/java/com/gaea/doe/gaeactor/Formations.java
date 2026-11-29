package com.gaea.doe.gaeactor;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.agentinst.pojo.Formation;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;

/**
 * 编队编成数组
 */
@Data
@Document(collection = "Formations") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("实例编队编成")
@JsonIgnoreProperties(ignoreUnknown = true)
@NoArgsConstructor
@AllArgsConstructor
public class Formations {
    // 编队编成数组
    @ApiModelProperty("编队编成数组")
    private List<Formation> formations;
}