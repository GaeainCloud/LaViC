package com.gaea.doe.pojo;

import io.swagger.annotations.ApiModel;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.Date;

/**
 * The type Intelligence.
 *
 * @Author lrr
 * @Date 2023 /4/7 14:42
 */
@Data
@Document(collection = "intelligence") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("情报信息")
public class Intelligence {
    /**
     * 开始时间
     */
    private Date createdTime;

    /**
     * 结束时间
     */
    private Date stopTime;

    /**
     * 经度
     */
    private Double longitude;

    /**
     * 纬度
     */
    private Double latitude;

    /**
     * 高度
     */
    private Double altitude;

    /**
     * 滚转角度
     */
    private Double roll;

    /**
     * 俯仰角度
     */
    private Double pitch;

    /**
     * 偏航角度
     */
    private Double yaw;

    /**
     * ip
     */
    private String ip;

    /**
     * 端口
     */
    private Integer port;

    /**
     * 文本
     */
    private String text;

    /**
     * 回复内容
     */
    private String reply;



    @Override
    public String toString() {
        return
                "longitude=" + longitude +
                ", latitude=" + latitude +
                ", altitude=" + altitude +
                ", roll=" + roll +
                ", pitch=" + pitch +
                ", yaw=" + yaw +
                ", text='" + text + '\'' +
                '}';
    }
}
