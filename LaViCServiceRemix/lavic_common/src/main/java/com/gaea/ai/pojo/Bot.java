package com.gaea.ai.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.fasterxml.jackson.annotation.JsonProperty;
import com.gaea.cmo.pojo.SimulationStatus;
import com.gaea.cmo.util.ResponseResult;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;

/**
 * Bot
 * <p>
 *
 * @author LRR
 * @since 2025/2/28
 */
@Data
@Document(collection = "Bot") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("机器人")
@JsonIgnoreProperties(ignoreUnknown = true)
@NoArgsConstructor
@AllArgsConstructor
public class Bot {
    /**
     * 机器人ID
     */
    @Id
    @ApiModelProperty("机器人Id")
    @JsonProperty("bot_id")
    private String botId;

    /**
     * 机器人名称
     */
    @ApiModelProperty("机器人名称")
    @JsonProperty("name")
    private String name;

    /**
     * 机器人描述
     */
    @ApiModelProperty("机器人描述")
    @JsonProperty("description")
    private String description;


    /**
     * 功能
     */
    @ApiModelProperty("功能")
    @JsonProperty("functions")
    private List<String> functions;


    /**
     * 机器人图标
     */
    @ApiModelProperty("机器人图标")
    @JsonProperty("icon_url")
    private String iconUrl;


    /**
     * 机器人参数 （预留字段）
     */
    @ApiModelProperty("机器人参数")
    private List<Object> botParams;

    /**
     * 请求接口
     */
    @ApiModelProperty("请求接口")
    @JsonProperty("requestUrl")
    private String requestUrl;


    /**
     * markdown转换接口
     */
    @ApiModelProperty("markdown转换接口")
    @JsonProperty("markItDownUrl")
    private String markItDownUrl;



    /**
     * 调用方式
     * coze
     * Decision
     * 后续添加
     */
    @ApiModelProperty("调用方式")
    @JsonProperty("requestType")
    private String requestType = "coze";


    /**
     * AI类型：
     * 通用 1
     * 专用 0
     */
    @ApiModelProperty("AI类型")
    private int AIType;


    /**
     * AI在页面显示的大小
     * large
     * medium
     * small
     */
    @ApiModelProperty("AI在页面显示的大小")
    private String AIWeightily;




}
