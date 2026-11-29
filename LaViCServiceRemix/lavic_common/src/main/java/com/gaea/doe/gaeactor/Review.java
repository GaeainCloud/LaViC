package com.gaea.doe.gaeactor;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

/**
 * Playback
 * <p>
 *
 * @author LRR
 * @since 2025/2/25
 */
@Data
@Document(collection = "Review") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("回放")
@JsonIgnoreProperties(ignoreUnknown = true)
@NoArgsConstructor
@AllArgsConstructor
public class Review {

    @ApiModelProperty("回放Id")
    @Id
    private String reviewdata;

    @ApiModelProperty("大小")
    private Long size;

    @ApiModelProperty("日期")
    private String date;

    @ApiModelProperty("想定ID")
    private String simid;

    @ApiModelProperty("想定名称")
    private String simname;

    @ApiModelProperty("回放名称")
    private String titlename;

    @ApiModelProperty("开始时间戳")
    private Long iTimeStampStart;

    @ApiModelProperty("结束时间��")
    private Long iTimeStampEnd;

    @ApiModelProperty("开始时间字符串")
    private String iTimeStampStartStr;

    @ApiModelProperty("结束时间字符串")
    private String iTimeStampEndStr;

    @ApiModelProperty("时间字符串")
    private String iTimeStampStr;

    @ApiModelProperty("数据大小")
    private Long iValidDataTotalLen;

    @ApiModelProperty("帧数")
    private Long iFrames;

    @ApiModelProperty("回放状态")
    private boolean reviewStatus = false;

    public Review(String reviewdata) {
        this.reviewdata = reviewdata;
        this.reviewStatus = true;
    }
}
