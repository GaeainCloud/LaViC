package com.gaea.log;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.TimeUtil;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;

/**
 * SimulationLog
 * <p>
 *
 * @author LRR
 * @since 2025/3/25
 */
@Data
@Document(collection = "OperateLog") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("操作日志")
@JsonIgnoreProperties(ignoreUnknown = true)
public class OperateLog {

    //日志id
    @Id
    @ApiModelProperty("日志id")
    private String logSig;

    // 操作时间
    @ApiModelProperty("操作时间")
    private String timestamp = TimeUtil.getCurrentTime();


    // 操作用户信息
    @ApiModelProperty("操作用户信息")
    private OperateUser userInfo;

    // 动作
    @ApiModelProperty("动作")
    private String action;


    // 模块类型
    @ApiModelProperty("模块类型")
    private String module;


    // 操作详情
    @ApiModelProperty("操作详情")
    private List<OperateDetail> details;

}
