package com.gaea.camp.pojo;

import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

/**
 * The type Camp.
 */
@Data
@Document(collection = "Camp") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("阵营以及敌我识别码")
@AllArgsConstructor
@NoArgsConstructor
public class Camp {

    /**
     * 阵营标识
     */
    @Id
    @ApiModelProperty("阵营标识")
    private String campSig = "camp_" + SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     *  阵营名称
     */
    @ApiModelProperty("阵营名称")
    private String campName;

    /**
     *  敌我识别码
     */
    @ApiModelProperty("敌我识别码")
    private String iffCode =  SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * icon
     */
    @ApiModelProperty("图标")
    private String campIcon;

    /**
     * 是否为导调方
     */
    @ApiModelProperty("是否为导调方")
    private Boolean isLeader = false;

    /**
     * 阵营颜色
     */
    @ApiModelProperty("阵营颜色")
    private String campColor;


    /**
     * 阵营颜色
     */
    @ApiModelProperty("阵营颜色 对象")
    private CampColor color;

    /**
     * 是否为内置角色
     */
    @ApiModelProperty("是否为内置角色")
    private boolean isBuiltIn = false;
}

