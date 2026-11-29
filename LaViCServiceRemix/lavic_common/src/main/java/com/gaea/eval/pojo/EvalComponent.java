package com.gaea.eval.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;

@Data
@Document(collection = "EvalComponent") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("评估组件")
@JsonIgnoreProperties(ignoreUnknown = true)
@NoArgsConstructor
@AllArgsConstructor
public class EvalComponent {
    /**
     * 组件唯一指纹
     */
    @ApiModelProperty("组件唯一指纹")
    private String evalComponentSig = SnowflakeIdGenerator.getInstance().nextId();

    /**
     * 组件类型
     */
    @ApiModelProperty("组件类型")
    private String componentType;

    /**
     * 组件名称
     */
    @ApiModelProperty("组件名称")
    private String componentName;

    /**
     * 类名
     */
    @ApiModelProperty("类名")
    private String componentNameI18n;


    /**
     * 组件输入端口类型
     */
    @ApiModelProperty("组件输入端口类型")
    private List<String> inputPortType;


    /**
     * 组件输出端口类型
     */
    @ApiModelProperty("组件输出端口类型")
    private List<String> outputPortType;
}
