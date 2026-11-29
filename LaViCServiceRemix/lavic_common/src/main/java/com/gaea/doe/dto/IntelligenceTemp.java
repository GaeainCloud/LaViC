package com.gaea.doe.dto;

import io.swagger.annotations.ApiModel;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.Date;

/**
 * The type Intelligence temp.
 *
 * @Author lrr
 * @Date 2023 /4/19 17:54
 */
@Data
@Document(collection = "intelligence") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("情报信息")
public class IntelligenceTemp {
    /**
     * 问题
     */
    private String question;

    /**
     * 提问时间
     */
    private Date questionTime;

    /**
     * 回复
     */
    private String response;

    /**
     * 回复时间
     */
    private Date responseTime;
}
