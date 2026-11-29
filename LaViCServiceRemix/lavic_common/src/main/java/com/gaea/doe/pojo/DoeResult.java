package com.gaea.doe.pojo;

import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;

/**
 * The type Doe instance.
 */
@Data
@Document(collection = "DoeResult") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("运行——  实验设计实例")
public class DoeResult {
    /**
     * doe 实例指纹
     */
    @ApiModelProperty("doe 实例指纹")
    @Id
    private String doeResultSignature = "doeinst_" + SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     *  关联实验设计配置指纹
     */
    @ApiModelProperty("关联实验设计配置指纹")
    private String attachedDoEConfigSig;

    /**
     *  参数采样
     */
    @ApiModelProperty("参数采样")
    private List<VarSample> varSamples;

    /**
     * 排优参考值
     */
    @ApiModelProperty("排优参考值")
    private Double refValue = 0.0;

    /**
     * 创建人信息
     */
    @ApiModelProperty("创建人信息")
    private Audit audit;
}

