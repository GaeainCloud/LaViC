package com.gaea.rlconfig.pojo;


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
 * proto文件中的字段
 */
@Data
@Document(collection = "ProtoField") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("观测空间参数池")
@JsonIgnoreProperties(ignoreUnknown = true)
@NoArgsConstructor
@AllArgsConstructor
public class ProtoField {
    /**
     * id
     */
    @Id
    private String fieldSig = "field_"+ SnowflakeIdGenerator.getInstance().nextId();

    /**
     * proto文件
     */
    private String proto;

    /**
     * message
     */
    private String message;

    /**
     * 字段名
     */
    private String field;

    /**
     * 字段中文名
     */
    private String fieldI18n;

    /**
     * 字段类型
     */
    private String fieldType;

    /**
     * 字段描述
     */
    private String desc;

    /**
     * 是否内置
     */
    private boolean isBuiltIn;

}